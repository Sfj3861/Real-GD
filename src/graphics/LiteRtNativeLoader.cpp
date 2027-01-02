#include "LiteRtNativeLoader.hpp"
#if defined(GEODE_IS_ANDROID)
#include <Geode/Geode.hpp>
#include <dlfcn.h>
#include <array>
#include <cmath>
#include <vector>
// Cocos' Android GL compatibility header aliases these GLES3 symbols to OES.
 // LiteRT includes GLES3 declarations, so remove the aliases in this translation unit.
#ifdef glBindVertexArray
#undef glBindVertexArray
#endif
#ifdef glDeleteVertexArrays
#undef glDeleteVertexArrays
#endif
#ifdef glGenVertexArrays
#undef glGenVertexArrays
#endif
#include "litert/cc/litert_compiled_model.h"
#include "litert/cc/litert_environment.h"
#include "litert/cc/litert_tensor_buffer.h"
using namespace geode::prelude;
namespace realdash { namespace {
struct Handles { void* runtime=nullptr; void* gpu=nullptr; bool attempted=false; bool succeeded=false; };
Handles& handles(){ static auto* h=new Handles(); return *h; }
void* loadLibrary(asp::fs::Path const& p,int flags){
 dlerror(); void* h=dlopen(p.c_str(),flags);
 if(!h){auto e=dlerror();log::error("RealDash dlopen '{}': {}",p.string(),e?e:"unknown");return nullptr;}
 log::info("RealDash loaded '{}'.",p.string()); return h;
}
bool infer(asp::fs::Path const& path){
 constexpr size_t n=256u*256u;
 auto env=litert::Environment::Create({});
 if(!env){log::error("LiteRT Environment::Create: {}",env.Error().Message());return false;}
 auto model=litert::CompiledModel::Create(*env,path.string(),litert::HwAccelerators::kCpu);
 if(!model){log::error("VDSR CompiledModel::Create: {}",model.Error().Message());return false;}
 auto in=model->CreateInputBuffers(0); if(!in){log::error("VDSR input buffers: {}",in.Error().Message());return false;}
 auto out=model->CreateOutputBuffers(0); if(!out){log::error("VDSR output buffers: {}",out.Error().Message());return false;}
 if(in->empty()||out->empty()){log::error("VDSR has no input/output tensors.");return false;}
 std::vector<float> x(n),y(n,0.f);
 for(size_t j=0;j<256;j++)for(size_t i=0;i<256;i++)x[j*256+i]=0.15f+0.55f*float(i)/255.f+0.10f*float(j)/255.f;
 auto w=(*in)[0].Write<float>(litert::Span<const float>(x.data(),x.size()));
 if(!w){log::error("VDSR input write: {}",w.Error().Message());return false;}
 auto run=model->Run(size_t{0},*in,*out);
 if(!run){log::error("VDSR inference: {}",run.Error().Message());return false;}
 auto read=(*out)[0].Read<float>(litert::Span<float>(y.data(),y.size()));
 if(!read){log::error("VDSR output read: {}",read.Error().Message());return false;}
 double sum=0; for(float v:y){if(!std::isfinite(v)){log::error("VDSR returned non-finite output.");return false;}sum+=v;}
 log::info("REALDASH VDSR REAL INFERENCE SUCCESS: 256x256 float tensor, checksum={:.6f}",sum);
 return true;
}
}}
namespace realdash {
LiteRtNativeStatus initializeLiteRtNativeRuntime(){
 LiteRtNativeStatus s; auto mod=Mod::get(); if(!mod){log::error("LiteRT: Geode mod unavailable.");return s;}
 auto dir=mod->getResourcesDir(); auto& h=handles(); auto runtime=dir/"libLiteRt.so";
 if(!runtime.exists()){log::error("LiteRT runtime missing: {}",runtime.string());return s;}
 if(!h.runtime)h.runtime=loadLibrary(runtime,RTLD_NOW|RTLD_GLOBAL);
 s.runtimeLoaded=h.runtime!=nullptr;
 constexpr std::array<char const*,2> names={"libLiteRtClGlAccelerator.so","libLiteRtClGpuAccelerator.so"};
 if(!h.gpu&&s.runtimeLoaded)for(auto name:names){auto p=dir/name;if(p.exists()){h.gpu=loadLibrary(p,RTLD_NOW|RTLD_LOCAL);if(h.gpu)break;}}
 s.gpuAcceleratorLoaded=h.gpu!=nullptr;
 auto model=dir/"vdsr_256_fp16.tflite"; s.modelPresent=model.exists();
 if(!s.modelPresent){log::error("VDSR model missing: {}",model.string());return s;}
 if(s.runtimeLoaded&&!h.attempted){h.attempted=true;h.succeeded=infer(model);}
 s.inferenceExecuted=h.succeeded;
 log::info("LiteRT status: runtime={} gpu={} model={} inference={}",s.runtimeLoaded?"yes":"no",s.gpuAcceleratorLoaded?"yes":"no",s.modelPresent?"yes":"no",s.inferenceExecuted?"success":"failed");
 return s;
}
}
#else
namespace realdash { LiteRtNativeStatus initializeLiteRtNativeRuntime(){return {};} }
#endif
