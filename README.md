
# What is this?

On the machines with NVIDIA R450 driver with `cuda-compat-12.x`, pytorch will crash because the `nvmlDeviceGetNvLinkRemoteDeviceType` symbol is not found in the `libnvidia-ml.so.1` library.

This is because pytorch directly open the `libnvidia-ml.so.1` library by using `dlopen`, and uses the `nvmlDeviceGetNvLinkRemoteDeviceType` symbol in the `torch/csrc/distributed/c10d/symm_mem/CudaDMAConnectivity.cpp#L76` file.



# How to compile by yourself?

Note:

You should replace the `/usr/local/cuda-12.4/targets/x86_64-linux/include/` with the path to the folder containing the `nvml.h` file.
You can use the `find` command like `find / -name "nvml.h"` to find the path to the folder containing the `nvml.h` file.

```bash
gcc -shared -fPIC -O2 -Wall -I/usr/local/cuda-12.4/targets/x86_64-linux/include/ -o libnvml_switch_stub.so interpose.c -ldl
```

# How to use?

If you are using the R450 driver, you can use this library to fix the issue.

```bash
export LD_PRELOAD=/absolute/path/to/drivers/libnvml_switch_stub.so
```

Export the environment variable, and run your training script.


# Applicability

When you are using the R450 driver, and FSDP or DeepSpeed to train your models(like Large Language Models), you may encounter the following issue:

```bash
RuntimeError: r.nvmlDeviceGetNvLinkRemoteDeviceType_ INTERNAL ASSERT FAILED at "/pytorch/c10/cuda/driver_api.cpp":33, please report a bug to PyTorch. Can't find nvmlDeviceGetNvLinkRemoteDeviceType: /lib64/libnvidia-ml.so.1: undefined symbol: nvmlDeviceGetNvLinkRemoteDeviceType
```

You can use this library to fix the issue, but I'm not sure if the nvlink will work correctly after you use this library. It may work slowly.

Potential alternative solutions:
```bash
# disable nvlink detection
export NCCL_DISABLE_NVLINK_DETECTION=1
```

# Requirements

- NVIDIA R450 driver
- CUDA Compat 12.x


# References

- https://github.com/pytorch/pytorch/blob/eccf561326147894d57482a5aba7a2290005b257/torch/csrc/distributed/c10d/symm_mem/CudaDMAConnectivity.cpp#L76
- https://github.com/pytorch/pytorch/blob/f4cf75688f0fd93466589addfb7d0ec33e46e3bf/c10/cuda/driver_api.cpp
- https://github.com/pytorch/pytorch/blob/f4cf75688f0fd93466589addfb7d0ec33e46e3bf/c10/cuda/driver_api.h#L65
- https://docs.nvidia.com/deploy/cuda-compatibility/forward-compatibility.html
