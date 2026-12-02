import os
import time
import logging
import struct
import requests
from dotenv import load_dotenv
import multiprocessing.shared_memory as sm
from python_ingest.shm_layout import SharedMemoryLayout, NUM_STRIKES

load_dotenv()
TOKEN = os.getenv("INDSTOCKS_API_TOKEN")
BASE_URL = "https://api.indstocks.com"

logging.basicConfig(level=logging.INFO, format="[%(asctime)s] %(levelname)s: %(message)s")
logger = logging.getLogger("INDstocksBridge")

def run_bridge():
    shm = None
    try:
        shm = sm.SharedMemory(name="nifty_edge_shm")
        logger.info("Successfully attached to shared memory segment: nifty_edge_shm")
    except FileNotFoundError:
        logger.error("Shared memory segment not found! Run shm_writer.py first.")
        return

    layout = SharedMemoryLayout.from_buffer(shm.buf)
    strike_block_size = 15904 // NUM_STRIKES

    headers = {"Authorization": TOKEN, "Content-Type": "application/json"}

    def get_active_expiry():
        try:
            res = requests.get(
                f"{BASE_URL}/market/instruments/expiries",
                headers=headers,
                params={"underlying": "NIFTY", "segment": "DERIVATIVE"},
                timeout=5
            )
            if res.status_code == 200:
                expiries = res.json().get("data", [])
                if expiries:
                    return expiries[0]
        except Exception as e:
            logger.warning(f"Could not fetch expiries: {e}")
        return "2026-10-13"

    expiry = get_active_expiry()
    logger.info(f"Target Nifty Expiry: {expiry}")
    underlying_scrip = "40000001"  # Nifty 50 Index underlying scrip ID[cite: 11]
    strike_count = NUM_STRIKES // 2

    seq = 0
    logger.info("Starting synchronized INDstocks Option Chain ingestion bridge...")

    try:
        while True:
            url = f"{BASE_URL}/market/option-chain"
            params = {
                "exchange": "NSE",
                "segment": "INDEX",
                "underlying-scrip": underlying_scrip,
                "expiry": expiry,
                "strike_count": strike_count
            }

            resp = requests.get(url, headers=headers, params=params, timeout=3)
            if resp.status_code == 200:
                payload = resp.json()
                data = payload.get("data", {})
                strikes_map = data.get("strikes", {})
                
                if strikes_map:
                    seq += 1
                    layout.seq = seq
                    layout.flags = 0x1
                    layout.num_strikes = NUM_STRIKES

                    sorted_strikes = sorted([int(s) for s in strikes_map.keys()])
                    
                    for i, strike_price in enumerate(sorted_strikes[:NUM_STRIKES]):
                        strike_info = strikes_map.get(str(strike_price), {})
                        ce_leg = strike_info.get("ce", {})
                        pe_leg = strike_info.get("pe", {})

                        call_oi = int(ce_leg.get("oi", 0))
                        put_oi = int(pe_leg.get("oi", 0))

                        offset = i * strike_block_size
                        # Pack: Strike Price (I), Put OI (I), Call OI (I)
                        packed = struct.pack("=III", strike_price, put_oi, call_oi)
                        for b_idx, val in enumerate(packed):
                            layout.strikes_data[offset + b_idx] = val

                    if seq % 5 == 0:
                        logger.info(f"Published Synchronized Chain Tick -> Seq: {seq}")
            else:
                logger.warning(f"Option Chain API Error {resp.status_code}: {resp.text}")

            time.sleep(1.0)

    except KeyboardInterrupt:
        logger.info("Bridge stopped by user.")
    finally:
        if shm:
            try:
                shm.close()
            except Exception:
                pass

if __name__ == "__main__":
    run_bridge()