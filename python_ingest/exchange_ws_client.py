import asyncio
import websockets
import ujson
import time
import sys
from shm_writer import SharedMemoryWriter, NUM_STRIKES

class ExchangeWebSocketIngestor:
    def __init__(self, ws_uri: str):
        self.ws_uri = ws_uri
        self.shm_writer = None
        self.running = False

    async def connect_and_listen(self):
        try:
            self.shm_writer = SharedMemoryWriter()
        except FileNotFoundError as e:
            print(f"[ERROR] {e}")
            sys.exit(1)

        self.running = True
        print(f"[AsyncWS] Connecting to exchange feed at {self.ws_uri}...")

        frame_tick_count = 0
        FRAME_BATCH_SIZE = NUM_STRIKES  # Swap upon receiving a complete chain frame

        while self.running:
            try:
                async with websockets.connect(self.ws_uri, ping_interval=20, ping_timeout=10) as websocket:
                    print("[AsyncWS] Connected to exchange WebSocket feed successfully!")
                    
                    async for raw_message in websocket:
                        t_start = time.time_ns()
                        tick = ujson.loads(raw_message)

                        # Acquire offline buffer for zero-copy write
                        inactive = self.shm_writer.get_inactive_chain()
                        
                        strike_idx = tick.get("strike_index", 30)
                        if 0 <= strike_idx < NUM_STRIKES:
                            # Update Call Contract
                            call_contract = inactive.calls[strike_idx]
                            call_contract.strike_price = tick.get("strike", 24500.0)
                            call_contract.bid_price = tick.get("bid", 190.0)
                            call_contract.ask_price = tick.get("ask", 195.0)
                            call_contract.last_price = tick.get("ltp", 192.5)
                            call_contract.volume = tick.get("volume", 5000)
                            call_contract.open_interest = tick.get("oi", 150000)
                            call_contract.timestamp_ns = t_start

                            # Update Put Contract (symmetric stub for testing)
                            put_contract = inactive.puts[strike_idx]
                            put_contract.strike_price = tick.get("strike", 24500.0)
                            put_contract.bid_price = max(1.0, 195.0 - tick.get("ltp", 192.5))
                            put_contract.bid_price = tick.get("bid", 180.0)
                            put_contract.ask_price = tick.get("ask", 185.0)
                            put_contract.last_price = tick.get("ltp", 182.5)
                            put_contract.volume = tick.get("volume", 4000)
                            put_contract.open_interest = tick.get("oi", 120000)
                            put_contract.timestamp_ns = t_start

                        # Update underlying spot and PCR telemetry
                        inactive.underlying_spot = tick.get("spot", 24500.0)
                        inactive.put_call_ratio = 1.05
                        inactive.timestamp_ns = t_start

                        frame_tick_count += 1

                        # Trigger atomic pointer swap upon completing a full frame of strikes
                        if frame_tick_count >= FRAME_BATCH_SIZE:
                            self.shm_writer.swap_buffers()
                            frame_tick_count = 0

            except (websockets.exceptions.ConnectionClosedError, websockets.exceptions.ConnectionClosedOK) as e:
                print(f"[AsyncWS] Connection lost ({e}). Reconnecting in 1 second...")
                await asyncio.sleep(1.0)
            except Exception as e:
                print(f"[AsyncWS] Unexpected error: {e}. Reconnecting in 2 seconds...")
                await asyncio.sleep(2.0)

    def stop(self):
        self.running = False
        if self.shm_writer:
            self.shm_writer.close()

if __name__ == "__main__":
    WS_URI = "ws://localhost:8765"
    ingestor = ExchangeWebSocketIngestor(WS_URI)
    try:
        asyncio.run(ingestor.connect_and_listen())
    except KeyboardInterrupt:
        print("\n[AsyncWS] Ingestor shutdown requested by user.")
        ingestor.stop()
