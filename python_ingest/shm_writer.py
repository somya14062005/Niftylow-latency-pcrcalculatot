import time
import ctypes
from python_ingest.shm_layout import SharedMemoryLayout
import multiprocessing.shared_memory as sm

shm_name = "nifty_edge_shm"
layout_size = ctypes.sizeof(SharedMemoryLayout)
try:
    shm = sm.SharedMemory(name=shm_name, create=True, size=layout_size)
except FileExistsError:
    shm = sm.SharedMemory(name=shm_name)
    if shm.size < layout_size:
        shm.close()
        shm.unlink()
        shm = sm.SharedMemory(name=shm_name, create=True, size=layout_size)

print(f"[Writer] Shared memory active. Size: {layout_size} bytes. Publishing ticks...")
seq = 0
try:
    while True:
        seq += 2
        time.sleep(1)
except KeyboardInterrupt:
    shm.close()
    print("[Writer] Stopped.")
