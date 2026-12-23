// SPDX-License-Identifier: MIT-0 OR 0BSD
// LIKHA Vulkan layer. Single presentation viewport, Windows x64, SDR, 2x.
#define VK_USE_PLATFORM_WIN32_KHR
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define PLATFORM_WINDOWS
#include <windows.h>
#include <vulkan/vulkan.h>
#include <vulkan/vk_layer.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include <api/include/ffx_api_loader.h>
#include <api/include/vk/ffx_api_vk.h>
#include <framegeneration/include/ffx_framegeneration.h>

#include <upscalers/include/ffx_upscale.h>
namespace {
using Clock=std::chrono::steady_clock;
PFN_vkGetInstanceProcAddr nextI;
PFN_vkGetDeviceProcAddr nextD;
std::unordered_map<void*,VkInstance> instances;
struct Device {
    VkPhysicalDevice gpu;
    PFN_vkCreateSwapchainKHR create;
    PFN_vkDestroySwapchainKHR destroy;
    PFN_vkQueuePresentKHR present;
    PFN_vkCreateImage image;
    PFN_vkDestroyImage drop;
};
std::recursive_mutex lock;
std::unordered_map<VkDevice,Device> devices;
std::unordered_map<void*,PFN_vkQueuePresentKHR> presents;
struct Tex {VkDevice device; VkFormat format; uint32_t w,h;};
std::unordered_map<VkImage,Tex> live;
void* key(void* x){return *static_cast<void**>(x);}
bool ok(VkResult r){return r==VK_SUCCESS||r==VK_SUBOPTIMAL_KHR;}
void status(const char* s){SetEnvironmentVariableA("LIKHA_FFX_STATUS",s);fprintf(stderr,"Likha: %s\n",s);}
struct Frame {
    uint64_t serial;
    VkImage depth,mv;
    uint32_t w,h,family,fullHeight;
    float camera[17];
    bool read(VkDevice d){
        char buf[1024]{};
        auto n=GetEnvironmentVariableA("LIKHA_FFX_FRAME",buf,sizeof(buf));
        if(!n||n>=sizeof(buf))return false;
        char* p=buf;
        auto num=[&](){return strtoull(p,&p,10);};
        serial=num();depth=(VkImage)num();mv=(VkImage)num();w=num();h=num();family=num();
        for(auto& x:camera)x=strtof(p,&p);
        fullHeight=num();
        auto valid=[&](VkImage image,VkFormat fmt){
            auto it=live.find(image);
            return it!=live.end() && it->second.device==d && it->second.format==fmt &&
                it->second.w==w && it->second.h==h;
        };
        return serial && fullHeight==h && w>=64 && h>=64 && camera[0]>0 && camera[1]>camera[0] &&
            valid(depth,VK_FORMAT_R32_SFLOAT)&&valid(mv,VK_FORMAT_R16G16_SFLOAT);
    }
};
struct Picture {VkImage image{};VkDeviceMemory memory{};};
constexpr auto rgba=FFX_API_SURFACE_FORMAT_R8G8B8A8_UNORM;
FfxApiResource resource(VkImage image,uint32_t fmt,uint32_t w,uint32_t h,bool write=false){
    FfxApiResource r{};
    r.resource=image;
    auto& desc=r.description;
    desc.type=FFX_API_RESOURCE_TYPE_TEXTURE2D;desc.format=fmt;desc.width=w;desc.height=h;
    desc.depth=desc.mipCount=1;
    desc.usage=write?FFX_API_RESOURCE_USAGE_UAV:FFX_API_RESOURCE_USAGE_READ_ONLY;
    r.state=write?FFX_API_RESOURCE_STATE_UNORDERED_ACCESS:FFX_API_RESOURCE_STATE_COMPUTE_READ;
    return r;
}
struct Session {
    VkDevice d; Device fn; VkSwapchainKHR sc;
    uint32_t w,h,bar;
    VkCommandPool pool{};VkCommandBuffer cmd{};
    VkSemaphore acquired{},ready{};
    VkFence fence{};
    std::vector<VkImage> images;
    std::vector<VkSemaphore> done;
    ffxFunctions api{};
    ffxContext ctx{};
    Picture src,dst,scaled;
    const bool sr=GetEnvironmentVariableA("LIKHA_SR",nullptr,0);
    const bool interpolate=GetEnvironmentVariableA("LIKHA_FG",nullptr,0);
    ffxContext up{};
    uint64_t id=0,last=0,pairs=0;
    bool off=false,reset=true;
    Clock::time_point timestamp{};
    Session(VkDevice dev,Device funcs,VkSwapchainKHR swap,VkExtent2D e):
        d(dev),fn(funcs),sc(swap),w(e.width),h(e.height-2*(e.height/14)),bar(e.height/14){}
    ~Session(){
        if(!pool && !ctx && !up)return;
        vkDeviceWaitIdle(d);
        if(ctx)api.DestroyContext(&ctx,nullptr);
        if(up)api.DestroyContext(&up,nullptr);
        for(auto p:{src,dst,scaled}){
            if(p.image)fn.drop(d,p.image,nullptr);
            if(p.memory)vkFreeMemory(d,p.memory,nullptr);
        }
        for(auto sem:done)if(sem)vkDestroySemaphore(d,sem,nullptr);
        if(acquired)vkDestroySemaphore(d,acquired,nullptr);
        if(ready)vkDestroySemaphore(d,ready,nullptr);
        if(fence)vkDestroyFence(d,fence,nullptr);
        if(pool)vkDestroyCommandPool(d,pool,nullptr);
    }
    bool picture(Picture& p){
        VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ci.imageType=VK_IMAGE_TYPE_2D;ci.format=VK_FORMAT_R8G8B8A8_UNORM;
        ci.extent={w,h,1};ci.mipLevels=ci.arrayLayers=1;ci.samples=VK_SAMPLE_COUNT_1_BIT;
        ci.usage=VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT|VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_STORAGE_BIT;
        if(fn.image(d,&ci,nullptr,&p.image))return false;
        VkMemoryRequirements req{};vkGetImageMemoryRequirements(d,p.image,&req);
        VkPhysicalDeviceMemoryProperties types{};vkGetPhysicalDeviceMemoryProperties(fn.gpu,&types);
        for(uint32_t i=0;i<types.memoryTypeCount;++i)if((req.memoryTypeBits&(1u<<i))&&(types.memoryTypes[i].propertyFlags&VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)){
            VkMemoryAllocateInfo a{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,nullptr,req.size,i};
            return !vkAllocateMemory(d,&a,nullptr,&p.memory)&&!vkBindImageMemory(d,p.image,p.memory,0);
        }
        return false;
    }
    bool init(uint32_t family){
        wchar_t path[32768]{};
        DWORD len=GetEnvironmentVariableW(L"LIKHA_FFX_LOADER",path,32768);
        if(!len||len>=32768)return false;
        static HMODULE loader=LoadLibraryExW(path,nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!loader){fprintf(stderr,"AMD FG: loader %lu\n",GetLastError());return false;}
        ffxLoadFunctions(&api,loader);
        if(!api.CreateContext||!api.Dispatch||!api.Configure||!api.DestroyContext)return false;
        ffxCreateBackendVKDesc backend{};
        backend.header.type=FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK;
        backend.deviceContext={d,fn.gpu,vkGetDeviceProcAddr};
        if(sr){
            ffxCreateContextDescUpscale u{};
            u.header={FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE,&backend.header};
            u.flags=FFX_UPSCALE_ENABLE_DEPTH_INVERTED|FFX_UPSCALE_ENABLE_MOTION_VECTORS_JITTER_CANCELLATION;
            u.maxRenderSize=u.maxUpscaleSize={w,h};
            if(api.CreateContext(&up,&u.header,nullptr)){up=nullptr;return false;}
            ffxQueryGetProviderVersion v{};
            v.header.type=FFX_API_QUERY_DESC_TYPE_GET_PROVIDER_VERSION;
            if(api.Query && !api.Query(&up,&v.header) && v.versionName)
                fprintf(stderr,"AMD SR provider %s\n",v.versionName);
        }
        if(interpolate){
        ffxCreateContextDescFrameGeneration desc{};
        desc.header={FFX_API_CREATE_CONTEXT_DESC_TYPE_FRAMEGENERATION,&backend.header};
        desc.flags=FFX_FRAMEGENERATION_ENABLE_DEPTH_INVERTED;
        desc.displaySize=desc.maxRenderSize={w,h};desc.backBufferFormat=rgba;
        fprintf(stderr,"AMD FG: creating %ux%u\n",w,h);
        if(auto code=api.CreateContext(&ctx,&desc.header,nullptr)){
            fprintf(stderr,"AMD FG: create failed %u\n",code);ctx=nullptr;return false;
        }
        ffxQueryGetProviderVersion version{};
        version.header.type=FFX_API_QUERY_DESC_TYPE_GET_PROVIDER_VERSION;
        if(api.Query && !api.Query(&ctx,&version.header) && version.versionName)
            fprintf(stderr,"AMD FG provider %s\n",version.versionName);
        }
        VkCommandPoolCreateInfo pi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,nullptr,VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,family};
        if(vkCreateCommandPool(d,&pi,nullptr,&pool))return false;
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,nullptr,pool,VK_COMMAND_BUFFER_LEVEL_PRIMARY,1};
        if(vkAllocateCommandBuffers(d,&ai,&cmd))return false;
        uint32_t n=0;
        if(vkGetSwapchainImagesKHR(d,sc,&n,nullptr)||n<3)return false;
        images.resize(n);done.resize(n);
        if(vkGetSwapchainImagesKHR(d,sc,&n,images.data()))return false;
        VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        for(auto& sem:done)if(vkCreateSemaphore(d,&si,nullptr,&sem))return false;
        VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,nullptr,VK_FENCE_CREATE_SIGNALED_BIT};
        return !vkCreateSemaphore(d,&si,nullptr,&acquired)&&!vkCreateSemaphore(d,&si,nullptr,&ready)&&
            !vkCreateFence(d,&fi,nullptr,&fence)&&picture(src)&&(!interpolate||picture(dst))&&(!sr||picture(scaled));
    }
    void transition(VkImage img,VkImageLayout before,VkImageLayout after){
        VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        b.image=img;b.oldLayout=before;b.newLayout=after;
        b.srcAccessMask=before==VK_IMAGE_LAYOUT_UNDEFINED?0:VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;
        b.dstAccessMask=VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;
        b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
        b.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,0,nullptr,0,nullptr,1,&b);
    }
    void blit(VkImage a,VkImage b,int from,int to,int rows,int width=0,int height=0){
        VkImageBlit box{};
        box.srcSubresource=box.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
        box.srcOffsets[0]={0,from,0};box.srcOffsets[1]={int(w),from+rows,1};
        box.dstOffsets[0]={0,to,0};box.dstOffsets[1]={width?width:int(w),to+(height?height:rows),1};
        vkCmdBlitImage(cmd,a,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,b,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&box,VK_FILTER_NEAREST);
    }
    bool record(Frame f,VkImage base){
        const auto now=Clock::now();
        float ms=std::chrono::duration<float,std::milli>(now-timestamp).count();
        timestamp=now;
        reset=reset||ms>160||last+1!=f.serial;
        last=f.serial;
        ffxConfigureDescFrameGeneration cf{};
        cf.header.type=FFX_API_CONFIGURE_DESC_TYPE_FRAMEGENERATION;
        cf.frameID=++id;cf.frameGenerationEnabled=true;
        cf.flags=FFX_FRAMEGENERATION_FLAG_NO_SWAPCHAIN_CONTEXT_NOTIFY;
        cf.generationRect={0,0,int(w),int(h)};
        if(interpolate)if(auto rc=api.Configure(&ctx,&cf.header)){fprintf(stderr,"AMD FG configure %u\n",rc);return false;}
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,nullptr,VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
        if(vkResetCommandBuffer(cmd,0)||vkBeginCommandBuffer(cmd,&begin))return false;
        transition(base,VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        transition(src.image,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        blit(base,src.image,bar,0,h,f.w,f.h);
        transition(src.image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        for(auto img:{f.depth,f.mv})transition(img,VK_IMAGE_LAYOUT_GENERAL,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        ffxDispatchDescFrameGenerationPrepareV2 pre{};
        pre.header.type=FFX_API_DISPATCH_DESC_TYPE_FRAMEGENERATION_PREPARE_V2;
        pre.frameID=id;pre.commandList=cmd;pre.renderSize={f.w,f.h};
        pre.jitterOffset={f.camera[3],f.camera[4]};
        pre.motionVectorScale={float(f.w),float(f.fullHeight)};
        pre.frameTimeDelta=reset?16.67f:ms;pre.reset=reset;
        pre.cameraNear=f.camera[0];pre.cameraFar=f.camera[1];pre.cameraFovAngleVertical=f.camera[2];
        pre.viewSpaceToMetersFactor=1;
        std::copy_n(f.camera+5,3,pre.cameraPosition);std::copy_n(f.camera+8,3,pre.cameraUp);
        std::copy_n(f.camera+11,3,pre.cameraRight);std::copy_n(f.camera+14,3,pre.cameraForward);
        pre.depth=resource(f.depth,FFX_API_SURFACE_FORMAT_R32_FLOAT,f.w,f.h);
        pre.motionVectors=resource(f.mv,FFX_API_SURFACE_FORMAT_R16G16_FLOAT,f.w,f.h);
        if(sr){
            transition(scaled.image,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_GENERAL);
            ffxDispatchDescUpscale u{};
            u.header.type=FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
            u.commandList=cmd;
            u.color=resource(src.image,rgba,w,h);
            u.depth=pre.depth;u.motionVectors=pre.motionVectors;
            u.output=resource(scaled.image,rgba,w,h,true);
            u.renderSize=pre.renderSize;u.upscaleSize={w,h};
            u.jitterOffset=pre.jitterOffset;u.motionVectorScale=pre.motionVectorScale;
            u.frameTimeDelta=pre.frameTimeDelta;u.reset=reset;
            u.cameraNear=pre.cameraNear;u.cameraFar=pre.cameraFar;
            u.cameraFovAngleVertical=pre.cameraFovAngleVertical;
            u.viewSpaceToMetersFactor=1;
            u.enableSharpening=true;u.sharpness=0.22f;
            if(auto rc=api.Dispatch(&up,&u.header)){fprintf(stderr,"AMD SR dispatch %u\n",rc);return false;}
            transition(scaled.image,VK_IMAGE_LAYOUT_GENERAL,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        }
        if(interpolate){
        transition(dst.image,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_GENERAL);
        if(auto rc=api.Dispatch(&ctx,&pre.header)){fprintf(stderr,"AMD FG prepare %u\n",rc);return false;}
        ffxDispatchDescFrameGeneration fg{};
        fg.header.type=FFX_API_DISPATCH_DESC_TYPE_FRAMEGENERATION;
        fg.commandList=cmd;fg.frameID=id;fg.reset=reset;fg.numGeneratedFrames=1;
        fg.generationRect=cf.generationRect;fg.minMaxLuminance[1]=100.0f;
        fg.presentColor=resource(sr?scaled.image:src.image,rgba,w,h);
        fg.outputs[0]=resource(dst.image,rgba,w,h,true);
        if(auto rc=api.Dispatch(&ctx,&fg.header)){fprintf(stderr,"AMD FG dispatch %u\n",rc);return false;}
        }
        for(auto img:{f.depth,f.mv})transition(img,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,VK_IMAGE_LAYOUT_GENERAL);
        if(interpolate)transition(dst.image,VK_IMAGE_LAYOUT_GENERAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        return true;
    }
    VkResult present(VkQueue q,const VkPresentInfoKHR* p){
        auto native=[&]{reset=true;return fn.present(q,p);};
        if(off||GetEnvironmentVariableA("LIKHA_UI_NATIVE",nullptr,0))return native();
        Frame f{};
        if(!f.read(d)||f.serial==last||f.w>w||f.h>h||(!sr&&(f.w!=w||f.h!=h))){
            if(!ctx && !off && !last)SetEnvironmentVariableA("LIKHA_FFX_STATUS","Awaiting GPU inputs");
            return native();
        }
        if(!pool&&!init(f.family)){status("Initialization failed - bypass");off=true;return native();}
        if(vkWaitForFences(d,1,&fence,VK_TRUE,UINT64_MAX)!=VK_SUCCESS)return VK_ERROR_DEVICE_LOST;
        uint32_t i=p->pImageIndices[0];VkImage base=images.at(i);
        if(!record(f,base)){status("Dispatch failed - bypass");off=true;return native();}
        uint32_t j=0;
        VkResult res;
        bool pair=interpolate&&!reset;
        if(pair){
        res=vkAcquireNextImageKHR(d,sc,100000000,acquired,VK_NULL_HANDLE,&j);
        if(!ok(res)){if(res==VK_TIMEOUT||res==VK_NOT_READY)return native();return res;}
        auto extra=images.at(j);
        transition(extra,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        blit(dst.image,extra,0,bar,h);
        blit(base,extra,0,0,bar);blit(base,extra,h+bar,h+bar,bar);
        transition(extra,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
        }
        if(sr){
            transition(scaled.image,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            transition(base,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            blit(scaled.image,base,0,bar,h);
        }
        transition(base,sr?VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
        if(vkEndCommandBuffer(cmd)||vkResetFences(d,1,&fence))return VK_ERROR_DEVICE_LOST;
        std::vector<VkSemaphore> waits;
        if(pair)waits.push_back(acquired);
        for(uint32_t k=0;k<p->waitSemaphoreCount;k++)waits.push_back(p->pWaitSemaphores[k]);
        std::vector<VkPipelineStageFlags> stages(waits.size(),VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
        VkSemaphore signals[]={done[j],done[i]};
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO,nullptr,uint32_t(waits.size()),waits.data(),stages.data(),1,&cmd,pair?2u:1u,pair?signals:signals+1};
        res=vkQueueSubmit(q,1,&submit,fence);
        if(res!=VK_SUCCESS)return res;
        if(pair){
        VkPresentInfoKHR gen{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,nullptr,1,signals,1,&sc,&j,nullptr};
        res=fn.present(q,&gen);
        if(!ok(res))return res;
        }
        auto original=*p;
        original.waitSemaphoreCount=1;original.pWaitSemaphores=&signals[1];
        res=fn.present(q,&original);
        if(ok(res)){
            if(pair)++pairs;
            if(id==2)status(sr?(interpolate?"SR + FG":"SR"):"FG");
            if(id==60)fprintf(stderr,"Likha: pairs=%llu\n",(unsigned long long)pairs);
            if(id==60)fprintf(stderr,"Likha: 60 submissions SR=%d FG=%d input=%ux%u output=%ux%u jitter=%.3f,%.3f\n",sr,interpolate,f.w,f.h,w,h,f.camera[3],f.camera[4]);
        }
        reset=false;
        return res;
    }
};
std::unordered_map<VkSwapchainKHR,std::unique_ptr<Session>> sessions;
VkResult VKAPI_CALL createInstance(const VkInstanceCreateInfo* ci,const VkAllocationCallbacks* a,VkInstance* out){
    auto p=(VkLayerInstanceCreateInfo*)ci->pNext;
    while(p&&(p->sType!=VK_STRUCTURE_TYPE_LOADER_INSTANCE_CREATE_INFO||p->function!=VK_LAYER_LINK_INFO))p=(VkLayerInstanceCreateInfo*)p->pNext;
    if(!p)return VK_ERROR_INITIALIZATION_FAILED;
    auto link=p->u.pLayerInfo;nextI=link->pfnNextGetInstanceProcAddr;p->u.pLayerInfo=link->pNext;
    auto rc=PFN_vkCreateInstance(nextI(nullptr,"vkCreateInstance"))(ci,a,out);
    if(!rc){std::lock_guard guard(lock);instances[key(*out)]=*out;}
    return rc;
}
VkResult VKAPI_CALL createDevice(VkPhysicalDevice gpu,const VkDeviceCreateInfo* ci,const VkAllocationCallbacks* a,VkDevice* out){
    auto p=(VkLayerDeviceCreateInfo*)ci->pNext;
    while(p&&(p->sType!=VK_STRUCTURE_TYPE_LOADER_DEVICE_CREATE_INFO||p->function!=VK_LAYER_LINK_INFO))p=(VkLayerDeviceCreateInfo*)p->pNext;
    if(!p)return VK_ERROR_INITIALIZATION_FAILED;
    auto link=p->u.pLayerInfo;auto proc=link->pfnNextGetDeviceProcAddr;p->u.pLayerInfo=link->pNext;
    VkInstance instance;
    {std::lock_guard guard(lock);instance=instances.at(key(gpu));}
    auto create=PFN_vkCreateDevice(link->pfnNextGetInstanceProcAddr(instance,"vkCreateDevice"));
    if(!create)return VK_ERROR_INITIALIZATION_FAILED;
    auto rc=create(gpu,ci,a,out);
    if(!rc){
        std::lock_guard guard(lock);nextD=proc;
        Device fn{gpu,PFN_vkCreateSwapchainKHR(proc(*out,"vkCreateSwapchainKHR")),
          PFN_vkDestroySwapchainKHR(proc(*out,"vkDestroySwapchainKHR")),PFN_vkQueuePresentKHR(proc(*out,"vkQueuePresentKHR")),
          PFN_vkCreateImage(proc(*out,"vkCreateImage")),PFN_vkDestroyImage(proc(*out,"vkDestroyImage"))};
        devices[*out]=fn;presents[key(*out)]=fn.present;
    }
    return rc;
}
VkResult VKAPI_CALL makeImage(VkDevice d,const VkImageCreateInfo* ci,const VkAllocationCallbacks* a,VkImage* out){
    std::lock_guard guard(lock);auto rc=devices.at(d).image(d,ci,a,out);
    if(!rc&&(ci->usage&VK_IMAGE_USAGE_STORAGE_BIT)&&(ci->usage&VK_IMAGE_USAGE_SAMPLED_BIT))
        live[*out]={d,ci->format,ci->extent.width,ci->extent.height};
    return rc;
}
void VKAPI_CALL dropImage(VkDevice d,VkImage img,const VkAllocationCallbacks* a){
    std::lock_guard guard(lock);live.erase(img);devices.at(d).drop(d,img,a);
}
VkResult VKAPI_CALL makeSwap(VkDevice d,const VkSwapchainCreateInfoKHR* ci,const VkAllocationCallbacks* a,VkSwapchainKHR* out){
    std::lock_guard guard(lock);auto fn=devices.at(d);auto copy=*ci;
    copy.imageUsage|=VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    auto instance=instances.at(key(fn.gpu));
    VkPhysicalDeviceProperties original{};
    PFN_vkGetPhysicalDeviceProperties(nextI(instance,"vkGetPhysicalDeviceProperties"))(fn.gpu,&original);
    uint32_t count=0;
    vkEnumeratePhysicalDevices(instance,&count,nullptr);
    std::vector<VkPhysicalDevice> candidates(count);
    vkEnumeratePhysicalDevices(instance,&count,candidates.data());
    fn.gpu=nullptr;
    for(auto gpu:candidates){
        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(gpu,&props);
        if(props.deviceID==original.deviceID && props.vendorID==original.vendorID){fn.gpu=gpu;break;}
    }
    if(!fn.gpu)return fn.create(d,ci,a,out);
    VkSurfaceCapabilitiesKHR caps{};
    bool usable=ci->imageExtent.width>=128&&ci->imageExtent.height>=128&&ci->imageColorSpace==VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    if(!vkGetPhysicalDeviceSurfaceCapabilitiesKHR(fn.gpu,ci->surface,&caps)){
        usable&=(caps.supportedUsageFlags&copy.imageUsage)==copy.imageUsage;
        copy.minImageCount=std::max(ci->minImageCount+1,3u);
        if(caps.maxImageCount)copy.minImageCount=std::min(copy.minImageCount,caps.maxImageCount);
        usable&=copy.minImageCount>caps.minImageCount;
    }
    if(!usable)return fn.create(d,ci,a,out);
    auto res=fn.create(d,&copy,a,out);
    if(!res){
        sessions.emplace(*out,std::make_unique<Session>(d,fn,*out,ci->imageExtent));
        status("Awaiting GPU inputs");
    }
    return res;
}
void VKAPI_CALL dropSwap(VkDevice d,VkSwapchainKHR sc,const VkAllocationCallbacks* a){
    std::lock_guard guard(lock);sessions.erase(sc);devices.at(d).destroy(d,sc,a);
}
VkResult VKAPI_CALL present(VkQueue q,const VkPresentInfoKHR* p){
    std::lock_guard guard(lock);
    if(p->swapchainCount==1){
        auto it=sessions.find(p->pSwapchains[0]);
        if(it!=sessions.end())return it->second->present(q,p);
    }
    return presents.at(key(q))(q,p);
}
PFN_vkVoidFunction lookup(const char* s){
#define PROC(name,f) if(!strcmp(s,"vk" #name))return PFN_vkVoidFunction(f)
    PROC(CreateDevice,createDevice);PROC(CreateInstance,createInstance);
    PROC(CreateSwapchainKHR,makeSwap);PROC(DestroySwapchainKHR,dropSwap);
    PROC(QueuePresentKHR,present);PROC(CreateImage,makeImage);PROC(DestroyImage,dropImage);
#undef PROC
    return nullptr;
}
PFN_vkVoidFunction VKAPI_CALL instanceProc(VkInstance i,const char* n){
    if(auto f=lookup(n))return f;
    return nextI?nextI(i,n):nullptr;
}
PFN_vkVoidFunction VKAPI_CALL deviceProc(VkDevice d,const char* n){
    if(auto f=lookup(n))return f;
    return nextD?nextD(d,n):nullptr;
}
}
extern "C" __declspec(dllexport) VkResult VKAPI_CALL vkNegotiateLoaderLayerInterfaceVersion(VkNegotiateLayerInterface* p){
    if(!p||p->loaderLayerInterfaceVersion<2)return VK_ERROR_INITIALIZATION_FAILED;
    p->loaderLayerInterfaceVersion=2;p->pfnGetInstanceProcAddr=instanceProc;
    p->pfnGetDeviceProcAddr=deviceProc;p->pfnGetPhysicalDeviceProcAddr=nullptr;
    return VK_SUCCESS;
}
