import time
import ujson
from shm_writer import SharedMemoryWriter, NUM_STRIKES

def run_benchmark():
    print("[Benchmark] Initializing SharedMemoryWriter for latency test...")
    writer = SharedMemoryWriter()
    
    sample_payload = ujson.dumps({
        "exchange": "NSE",
        "token": 26030,
        "symbol": "NIFTY26OCT24500CE",
        "spot": 24500.0,
        "strike_index": 30,
        "strike": 24500.0,
        "bid": 190.5,
        "ask": 191.0,
        "ltp": 190.75,
        "volume": 25400,
        "oi": 450000
    })

    iterations = 10000
    print(f"[Benchmark] Running {iterations} tick ingestion and SHM write cycles...")

    start_ns = time.time_ns()
    
    for _ in range(iterations):
        t0 = time.time_ns()
        tick = ujson.loads(sample_payload)
        inactive = writer.get_inactive_chain()
        
        idx = tick["strike_index"]
        contract = inactive.calls[idx]
        contract.last_price = tick["ltp"]
        contract.bid_price = tick["bid"]
        contract.ask_price = tick["ask"]
        contract.volume = tick["volume"]
        contract.open_interest = tick["oi"]
        contract.timestamp_ns = t0

        writer.swap_buffers()

    end_ns = time.time_ns()
    total_duration_us = (end_ns - start_ns) / 1000.0
    avg_latency_us = total_duration_us / iterations

    print("==========================================")
    print(f" Total Benchmark Time: {total_duration_us:.2f} microseconds")
    print(f" Average Tick Ingestion & SHM Latency: {avg_latency_us:.3f} us / tick")
    print("==========================================")

    writer.close()

if __name__ == "__main__":
    run_benchmark()
