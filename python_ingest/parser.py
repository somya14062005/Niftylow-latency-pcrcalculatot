import ujson

class FastTickParser:
    @staticmethod
    def parse_and_strip(raw_bytes: bytes) -> dict:
        """
        Parses JSON/binary payload via ujson and strips all non-essential text fields,
        retaining only raw floating-point numbers and integer identifiers for O(1) memory mapping.
        """
        data = ujson.loads(raw_bytes)
        
        # Strip string overhead; retain raw numeric primitives
        return {
            "spot": float(data.get("spot", 24500.0)),
            "strike_index": int(data.get("strike_index", 30)),
            "strike": float(data.get("strike", 24500.0)),
            "bid": float(data.get("bid", 190.0)),
            "ask": float(data.get("ask", 195.0)),
            "ltp": float(data.get("ltp", 192.5)),
            "volume": int(data.get("volume", 5000)),
            "oi": int(data.get("oi", 150000))
        }

if __name__ == "__main__":
    # Test parser payload stripping
    mock_payload = b'{"exchange": "NSE", "token": 26000, "symbol": "NIFTY26OCT24500CE", "spot": 24512.25, "strike_index": 30, "strike": 24500.0, "bid": 194.5, "ask": 195.0, "ltp": 194.75, "volume": 12450, "oi": 450000}'
    parsed = FastTickParser.parse_and_strip(mock_payload)
    print("[Parser Test] Stripped raw numeric payload:", parsed)
