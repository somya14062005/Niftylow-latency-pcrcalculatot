# NiftyEdge: Low-Latency Options Trading & Analytics Engine

NiftyEdge is a high-frequency trading (HFT) quantitative options analytics and execution platform built in C++20 for high-volume derivative contracts (Nifty 50 / Sensex).

## Phase 1: Zero-Allocation Core Data Structures

### 1. Cache Line Alignment (`OptionContract`)
- **Size**: 64 bytes (exact CPU cache line size)
- **Alignment**: `alignas(64)`
- **Design Rationale**: Eliminates cache line splitting across standard x86_64 L1/L2 cache boundaries, preventing dual L1 data cache fetches per contract update.

#### Structural Layout & Offsets
| Field | Type | Size | Offset | Purpose |
| :--- | :--- | :--- | :--- | :--- |
| `timestamp_ns` | `uint64_t` | 8 bytes | `0` | Nanosecond epoch timestamp |
| `strike_price` | `double` | 8 bytes | `8` | Option strike price |
| `last_price` | `double` | 8 bytes | `16` | Last traded price |
| `bid_price` | `double` | 8 bytes | `24` | Best bid price |
| `ask_price` | `double` | 8 bytes | `32` | Best ask price |
| `bid_size` | `uint32_t` | 4 bytes | `40` | Best bid quantity |
| `ask_size` | `uint32_t` | 4 bytes | `44` | Best ask quantity |
| `volume` | `uint32_t` | 4 bytes | `48` | Accumulated volume |
| `open_interest` | `uint32_t` | 4 bytes | `52` | Total open interest |
| `option_type` | `char` | 1 byte | `56` | `'C'` (Call) or `'P'` (Put) |
| `symbol` | `char[7]` | 7 bytes | `57` | Null-terminated string ("NIFTY\0") |

---

### 2. Static Memory Layout (`OptionChain`)
- **Structure**: Pre-allocated `std::array<OptionContract, 61>` for Calls and Puts (30 OTM, 1 ATM, 30 ITM).
- **Total Size**: 7,872 bytes aligned to 64-byte boundary.
- **Zero-Allocation**: No heap allocations (`new`/`malloc`) on the hot execution path.

---

### 3. Verification & Safety Guards
- **Heap Guard**: Overridden global `operator new` triggers `std::abort()` if dynamic allocations occur inside hot paths.
- **Valgrind Memcheck**: Clean memory footprint (`0 errors from 0 contexts`).

## Phase 2: Shared-Memory IPC & Live PCR Engine
- **Shared Memory & Ingestion:** Streams market data via Python ingestion modules (`python_ingest/`) into shared memory buffers (`shm_layout.py`, `shm_mapper.py`, `shm_writer.py`, `src/shm_reader.cpp`) without heap allocations on the hot path.
- **Put-Call Ratio (PCR) Analytics:** Computes real-time strike and option-chain Put-Call Ratio metrics (`python_ingest/pcr_engine.py`, `tests/test_pcr.cpp`) alongside C++ writer/reader daemons (`src/writer_daemon.cpp`, `src/reader_main.cpp`).
