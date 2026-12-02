import asyncio
import websockets
import ujson
import random

async def mock_exchange_handler(websocket):
    print("[MockServer] Client connected to exchange feed.")
    try:
        spot = 24500.0
        while True:
            spot += random.choice([-1.5, -0.5, 0.5, 1.0, 1.5])
            strike_idx = random.randint(25, 35)
            strike = 24350.0 + (strike_idx * 10)
            ltp = round(random.uniform(150.0, 250.0), 2)
            
            payload = {
                "exchange": "NSE",
                "token": 26000 + strike_idx,
                "symbol": f"NIFTY26OCT{int(strike)}CE",
                "spot": spot,
                "strike_index": strike_idx,
                "strike": strike,
                "bid": ltp - 0.5,
                "ask": ltp + 0.5,
                "ltp": ltp,
                "volume": random.randint(1000, 50000),
                "oi": random.randint(100000, 800000)
            }
            
            await websocket.send(ujson.dumps(payload))
            await asyncio.sleep(0.01) # 100 ticks per second stream rate
            
    except websockets.exceptions.ConnectionClosed:
        print("[MockServer] Client disconnected.")

async def main():
    async with websockets.serve(mock_exchange_handler, "localhost", 8765):
        print("[MockServer] Mock exchange WebSocket server running on ws://localhost:8765")
        await asyncio.Future()  # run forever

if __name__ == "__main__":
    asyncio.run(main())
