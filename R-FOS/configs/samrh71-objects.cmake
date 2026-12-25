# Generic Cortex-M7 freestanding compile check with Clang. No board link.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_COMPILER clang)
set(CMAKE_C_COMPILER_TARGET thumbv7em-none-eabi)
set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-m7 -mthumb -ffreestanding")
set(RF_OBJECT_ONLY ON CACHE BOOL "" FORCE)
