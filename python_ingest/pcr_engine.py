import struct
import time
import multiprocessing.shared_memory as sm
from python_ingest.shm_layout import SharedMemoryLayout, NUM_STRIKES

def run_strike_pcr_monitor():
    print("[PCR Engine] Starting Broker-Synchronized PCR Ladder...")
    
    shm = None
    try:
        shm = sm.SharedMemory(name="nifty_edge_shm")
    except FileNotFoundError:
        print("[PCR Engine Error] Shared memory segment not found. Run shm_writer.py first.")
        return

    layout = SharedMemoryLayout.from_buffer(shm.buf)
    strike_block_size = 15904 // NUM_STRIKES

    try:
        while True:
            current_seq = layout.seq
            print(f"\n==================================================")
            print(f" [NiftyEdge] Live Broker-Synced Ladder | Seq: {current_seq}")
            print(f"==================================================")
            print(f" {'STRIKE':<10} | {'PUT OI':<12} | {'CALL OI':<12} | {'PCR':<8} | {'BIAS'}")
            print(f"--------------------------------------------------")

            total_put = 0
            total_call = 0

            for i in range(NUM_STRIKES):
                offset = i * strike_block_size
                chunk = layout.strikes_data[offset : offset + 12]
                
                if len(chunk) >= 12:
                    # Unpack exact strike price, Put OI, and Call OI written by the bridge
                    strike_price, put_oi, call_oi = struct.unpack("=III", bytes(chunk))
                    
                    if strike_price == 0:
                        continue

                    total_call += call_oi
                    total_put += put_oi

                    strike_pcr = (put_oi / call_oi) if call_oi > 0 else 0.0

                    if strike_pcr > 1.2:
                        bias = "BULLISH"
                    elif strike_pcr < 0.8:
                        bias = "BEARISH"
                    else:
                        bias = "NEUTRAL"

                    print(f" {strike_price:<10} | {put_oi:<12,} | {call_oi:<12,} | {strike_pcr:<8.2f} | {bias}")

            agg_pcr = (total_put / total_call) if total_call > 0 else 0.0
            print(f"--------------------------------------------------")
            print(f" AGGREGATE MARKET PCR: {agg_pcr:.4f}")
            print(f"==================================================")

            time.sleep(2.0)

    except KeyboardInterrupt:
        print("\n[PCR Engine] Stopped.")
    finally:
        if shm:
            shm.close()

if __name__ == "__main__":
    run_strike_pcr_monitor()