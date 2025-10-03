

# 功能: hook掉r450版本驱动libnvidia-ml.so.1中的nvmlDeviceGetNvLinkRemoteDeviceType符号, 返回NV12(每 GPU 12 条到 NVSwitch)
# fuck: pytorch的torch/csrc/distributed/c10d/symm_mem/CudaDMAConnectivity.cpp#L76文件中直接使用nvmlDeviceGetNvLinkRemoteDeviceType符号, 导致compat库的前向兼容功能失效
# 参考: https://github.com/pytorch/pytorch/blob/eccf561326147894d57482a5aba7a2290005b257/torch/csrc/distributed/c10d/symm_mem/CudaDMAConnectivity.cpp#L76

# 编译: 确保系统有 nvml.h（通常在 CUDA toolkit 或驱动开发包里）。
# 可以使用find命令查找: find / -name "nvml.h"
# 必须使用 -I/usr/local/cuda-12.4/targets/x86_64-linux/include/ 指定nvml.h头文件所在的路径, 否则编译失败
gcc -shared -fPIC -O2 -Wall -I/usr/local/cuda-12.4/targets/x86_64-linux/include/ -o libnvml_switch_stub.so interpose.c -ldl

# 使用nvml_switch_stub.so
export LD_PRELOAD=/absolute/path/to/drivers/libnvml_switch_stub.so

# 验证: 运行时会打印一行 “[nvml-stub] Using SWITCH link count = ...” 确认 stub 生效。
# 训练不再因 “Can't find nvmlDeviceGetNvLinkRemoteDeviceType” 断言崩溃。
# 如果你在 PyTorch 中打印/查看 NVLinkDetector 结果，应为每对 GPU 的矩阵值为你设定的 N（例如 12）。





