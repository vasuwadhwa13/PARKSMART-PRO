# PARKSMART PRO — DSA Architecture

## Capacity and allocation model

The parking facility contains three independent zones of 20 bays each: A-01…A-20, B-01…B-20 and C-01…C-20. Total capacity is 60. The backend uses `slot_used[3][20]`; a vehicle can only consume a free bay in its requested zone. The frontend displays all 60 bays grouped by zone.

## Data structures actually implemented

| DSA | Implementation | Project use | Complexity / notes |
|---|---|---|---|
| Singly Linked List | `Vehicle *vehicle_head` | Primary active vehicle records | Insert at head O(1); traversal O(n) |
| Binary Search Tree | Registration key → vehicle pointer | Registration lookup and deletion | Average O(log n), worst O(n); not self-balancing |
| B-Tree | Minimum degree 2; max 3 keys/node | Numeric vehicle ID index | O(log n) search/insert/delete when maintained balanced |
| Merge Sort | Sort active numeric IDs | Prepare ID array for binary search | O(n log n) time, O(n) auxiliary memory |
| Binary Search | Sorted ID array | Locate numeric vehicle ID | O(log n) after sorting |
| Linked Queue | Head/tail waitlist | FIFO waitlist and promotion | Enqueue/dequeue O(1) |
| Linked Stack | Activity node at top | Newest-first activity feed | Push O(1); capped at 50 events |
| Weighted Graph | Adjacency matrix | Indoor route model | V=9 demo nodes |
| Dijkstra | Array-based minimum-distance selection | Lowest-weight route to a zone | O(V²) with this adjacency-matrix implementation |
| Dynamic allocation | `calloc`/`free` | Runtime nodes and indexes | Depends on structure operation |

## Index consistency

- The linked list owns active `Vehicle` records.
- The BST stores pointers to those records and is updated on park/exit.
- The B-Tree stores active numeric IDs. The exit operation now deletes the ID from the B-Tree as well as deleting the BST key and linked-list record.
- The ID search performs a B-Tree membership check, Merge Sort + Binary Search over active IDs, and then locates the matching linked-list record. Total lookup cost includes O(n log n) sorting and O(n) record retrieval; do not describe the entire endpoint as O(log n).

## Queue correctness

The queue head is not removed until `park_vehicle` successfully allocates a bay in the requested zone. If that zone is full or invalid, the queued request remains in place.

## Persistence

`data/vehicles.txt` stores active records. `data/history.txt` stores completed exits and charges. Data files are relative to the `backend` working directory; the provided Windows launcher changes to that directory before running.

## API

- `GET /api/vehicles` — all active records, all 60 bays, overall and per-zone counts
- `GET /api/search?reg=...` — BST lookup
- `GET /api/id-search?id=...` — B-Tree + Merge Sort + Binary Search demonstration
- `GET /api/dsa` — active node, queue, stack and zone counters
- `GET /api/waitlist`, `POST /api/waitlist`, `POST /api/waitlist/promote`
- `GET /api/activity`
- `GET /api/route?zone=A|B|C`
- `POST /api/park`, `POST /api/exit`

## Honest placement explanation

Explain the role of each structure, why it is appropriate, and its actual complexity. The BST can degenerate; the B-Tree remains balanced by splitting/borrowing/merging; binary search requires sorted data; and Dijkstra finds a minimum-weight route only for the supplied graph and edge weights.


## Parking timestamp and role tracking

- `entry_time` is stored as a Unix timestamp when a vehicle is allocated.
- The current charge is `max(1, ceil((now - entry_time) / 3600)) * ₹30`.
- The C server is authoritative for elapsed time and current charges; the JavaScript timer only refreshes the display.
- A per-vehicle tracking ID allows a customer to retrieve only their own active session.
- Admin management APIs require a successful administrator login session. Customer tracking uses the tracking ID and does not expose the full vehicle list.
- Active-record persistence includes the tracking ID; legacy seven-field vehicle records are loaded and assigned a tracking ID on load.


## Vehicle departure / checkout

- Checkout finds the active vehicle using the registration Binary Search Tree.
- Elapsed time is calculated from the stored entry timestamp; billing rounds up to started hours.
- On successful checkout, the singly linked-list node is unlinked and freed, the BST registration key and B-Tree numeric ID are deleted, and the slot occupancy array is cleared.
- Exit history records entry timestamp, exit timestamp, elapsed seconds and final charge.

## Parking-space route visualization

- A weighted adjacency matrix represents the entrance, lobby, floor corridors, ramps and zone gates.
- Dijkstra's algorithm finds the shortest route from the entrance to the selected zone gate.
- The assigned bay number determines aisle and bay-branch segments, producing a route ending at the exact slot.
- The read-only route endpoint is available to customers and administrators.
- Graph distances are illustrative model units and should be calibrated against a real building map before operational use.
