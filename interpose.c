#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <nvml.h>

/* 指向真实 dlsym 的函数指针 */
typedef void* (*dlsym_fn_t)(void*, const char*);
static dlsym_fn_t real_dlsym = NULL;

/* 可配置的"每个 GPU 接 NVSwitch 的 NVLink 条数"，默认 12 */
static unsigned int g_switch_links = 12;

/* 我们的 stub：当前端请求 nvmlDeviceGetNvLinkRemoteDeviceType 时返回此函数指针 */
static nvmlReturn_t my_nvmlDeviceGetNvLinkRemoteDeviceType(nvmlDevice_t device,
                                                           unsigned int link,
                                                           nvmlIntNvLinkDeviceType_t *ptype) {
  if (link < g_switch_links) {
    if (ptype) {
      *ptype = NVML_NVLINK_DEVICE_TYPE_SWITCH;
    }
    return NVML_SUCCESS;
  }
  return NVML_ERROR_NOT_SUPPORTED;
}

/* 构造器：初始化 real_dlsym，并读取环境变量 NVML_STUB_SWITCH_LINKS */
__attribute__((constructor))
static void init_interceptor(void) {
  real_dlsym = (dlsym_fn_t)dlsym(RTLD_NEXT, "dlsym");
  const char *env = getenv("NVML_STUB_SWITCH_LINKS");
  if (env && *env) {
    char *endp = NULL;
    long v = strtol(env, &endp, 10);
    if (endp && *endp == '\0' && v >= 0 && v <= 1024) {
      g_switch_links = (unsigned int)v;
    } else {
      fprintf(stderr, "[nvml-stub] Invalid NVML_STUB_SWITCH_LINKS=%s, keep default %u\n",
              env, g_switch_links);
    }
  }
  fprintf(stderr, "[nvml-stub] Using SWITCH link count = %u\n", g_switch_links);
}

/* 拦截 dlsym：仅对 nvmlDeviceGetNvLinkRemoteDeviceType 返回我们的 stub，其他符号转发 */
void *dlsym(void* handle, const char* symbol) {
  if (!real_dlsym) {
    real_dlsym = (dlsym_fn_t)dlvsym(RTLD_NEXT, "dlsym", "GLIBC_2.2.5");
    if (!real_dlsym) {
      real_dlsym = (dlsym_fn_t)dlsym(RTLD_NEXT, "dlsym");
    }
  }
  
  if (symbol && strcmp(symbol, "nvmlDeviceGetNvLinkRemoteDeviceType") == 0) {
    return (void*)&my_nvmlDeviceGetNvLinkRemoteDeviceType;
  }
  
  return real_dlsym(handle, symbol);
}