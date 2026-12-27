# PARKSMART PRO — Placement / Teacher Demonstration

1. Launch with `START_PARKSMART.bat`. Explain that the browser UI calls a local C HTTP server.
2. Point out the capacity model: 20 spaces each in Zones A, B and C, 60 total.
3. Register a sample vehicle in Zone A. Show allocation to A-01 and the active linked-list count.
4. Register a second vehicle in Zone B. Show that its bay numbering is independent (B-01).
5. Search by registration number. Explain the ordinary BST lookup and its average/worst-case complexity.
6. Search by numeric ID in the DSA Command Centre. Explain the B-Tree membership index and Merge Sort + Binary Search pipeline.
7. Exit a vehicle. Explain linked-list removal, BST deletion, B-Tree deletion and slot reuse.
8. Add two sample vehicles to the waiting queue. Explain enqueue at tail and FIFO promotion from head.
9. Try promoting into a full zone. Explain that the queue head is retained if allocation fails.
10. Open the activity feed. Explain the linked stack and LIFO order.
11. Request a route to each zone. Explain the weighted graph and Dijkstra algorithm; weights are illustrative.
12. Show `docs/DSA_ARCHITECTURE.md` and discuss complexity honestly.

## Safe sample records

- PB10AB1234 — Asha — Car — Zone A
- PB08CD5678 — Kabir — Bike — Zone B
- PB12EF9012 — Meera — SUV — Zone C

Use invented demo details only. Do not enter real personal information during a public demonstration.


## Live billing and customer tracking demonstration

1. Start PARKSMART and sign in as administrator using the configured PIN (default academic demo PIN: `246810`).
2. Register a sample vehicle. Note the entry timestamp and hand the displayed private tracking ID to the demo customer.
3. Open a separate browser/incognito window and choose Customer Tracking. Enter the tracking ID.
4. Show that the customer sees only their own vehicle, slot, entry timestamp, live duration and current charge.
5. Explain the tariff: ₹30 per started hour, minimum ₹30. The C server calculates the bill from the stored entry timestamp; the browser timer is only a live display.
6. Refresh the customer page and show that the timer continues from the original timestamp.
7. Return to the admin workspace, show all active records and tracking IDs, then exit the vehicle to demonstrate final server-side billing.

Default admin PIN is for local classroom demonstration only. Set `PARKSMART_ADMIN_PIN` before launching if you want a different PIN.
