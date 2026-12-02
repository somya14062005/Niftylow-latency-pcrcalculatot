import ctypes

NUM_STRIKES = 61
SHM_SIZE = 15936
# seq (8) + flags (4) + num_strikes (4) = 16; remaining payload is 15920.
# 15904 was the previous payload and produced sizeof==15920, which failed the mapper.
STRIKES_DATA_SIZE = SHM_SIZE - ctypes.sizeof(ctypes.c_uint64) - ctypes.sizeof(ctypes.c_uint32) * 2


class SharedMemoryLayout(ctypes.Structure):
    _fields_ = [
        ("seq", ctypes.c_uint64),
        ("flags", ctypes.c_uint32),
        ("num_strikes", ctypes.c_uint32),
        ("strikes_data", ctypes.c_ubyte * STRIKES_DATA_SIZE),
    ]


if ctypes.sizeof(SharedMemoryLayout) != SHM_SIZE:
    raise RuntimeError(
        f"SharedMemoryLayout is {ctypes.sizeof(SharedMemoryLayout)} bytes, expected {SHM_SIZE}"
    )
