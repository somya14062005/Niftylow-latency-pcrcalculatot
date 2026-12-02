import os
import mmap
import ctypes

SHM_NAME = "/nifty_edge_shm"
NUM_STRIKES = 55

class OptionContract(ctypes.Structure):
    _pack_ = 8
    _fields_ = [
        ("strike_price", ctypes.c_double),
        ("bid_price", ctypes.c_double),
        ("ask_price", ctypes.c_double),
        ("last_price", ctypes.c_double),
        ("volume", ctypes.c_uint64),
        ("open_interest", ctypes.c_uint64),
        ("implied_volatility", ctypes.c_double),
        ("delta", ctypes.c_double),
        ("timestamp_ns", ctypes.c_uint64)
    ]

class OptionChain(ctypes.Structure):
    _pack_ = 8
    _fields_ = [
        ("calls", OptionContract * NUM_STRIKES),
        ("puts", OptionContract * NUM_STRIKES),
        ("underlying_spot", ctypes.c_double),
        ("put_call_ratio", ctypes.c_double),
        ("timestamp_ns", ctypes.c_uint64)
    ]

class SharedMemoryLayout(ctypes.Structure):
    _pack_ = 8
    _fields_ = [
        ("writer_pid", ctypes.c_uint64),
        ("heartbeat_counter", ctypes.c_uint64),
        ("last_updated_ns", ctypes.c_uint64),
        ("is_clean_shutdown", ctypes.c_bool),
        ("_pad1", ctypes.c_ubyte * 7),
        ("sequence_number", ctypes.c_uint64),
        ("active_buffer_index", ctypes.c_ubyte),
        ("_pad2", ctypes.c_ubyte * 7),
        ("buffer_a", OptionChain),
        ("buffer_b", OptionChain)
    ]

def verify_shm_mapping():
    shm_path = f"/dev/shm{SHM_NAME}"
    if not os.path.exists(shm_path):
        print(f"[ERROR] Shared memory file {shm_path} not found. Start the C++ writer process first.")
        return

    fd = os.open(shm_path, os.O_RDWR)
    file_size = os.fstat(fd).st_size
    
    buf = mmap.mmap(fd, file_size, mmap.MAP_SHARED, mmap.PROT_READ | mmap.PROT_WRITE)
    layout = SharedMemoryLayout.from_buffer(buf)

    print(f"[SHM Mapper] Successfully mapped C++ layout!")
    print(f"[SHM Mapper] Current Active Buffer Index: {layout.active_buffer_index}")
    print(f"[SHM Mapper] Current Sequence Number: {layout.sequence_number}")

    # Clear layout reference before closing mmap buffer
    del layout
    buf.close()
    os.close(fd)
    print("SUCCESS: Day 25 Python SHM Mapping Verified!")

if __name__ == "__main__":
    verify_shm_mapping()
