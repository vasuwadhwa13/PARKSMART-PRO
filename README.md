# PARKSMART v3 – Smart Parking PARKSMART – Smart Parking & Vehicle Management System Vehicle Management System

A C-based DSA project with an HTML/CSS/JavaScript dashboard.

## Start the project (Windows)

1. Install MSYS2 UCRT64 GCC and add `C:\msys64\ucrt64\bin` to Windows PATH.
2. Keep `backend`, `frontend`, `data`, and `START_PARKSMART.bat` together in the project root.
3. Double-click `START_PARKSMART.bat`. It stops an older PARKSMART executable, compiles the latest C source and opens the dashboard.
4. Keep the separate **PARKSMART C SERVER** terminal window open while using the app.
5. Stop the server with Ctrl+C in its server window.

No repeated manual GCC commands are needed after setup.

## Main features

- Vehicle registration, allocation, search, exit/deallocation and hourly billing.
- Visual slot status and zone/floor route guide.
- FIFO waiting list with queue promotion.
- DSA Command Centre: active linked-list count, BST/B-Tree indexes, binary ID lookup, queue and stack activity.
- Weighted graph route calculation using Dijkstra's shortest-path algorithm.
- Persistent active vehicle records and exit history in `data/`.

## DSA concepts demonstrated

Singly Linked List, Binary Search Tree, B-Tree insertion/search, Binary Search, FIFO Queue, LIFO Stack, Merge Sort, Weighted Graph, Dijkstra's Algorithm and dynamic memory allocation.

See `docs/DSA_ARCHITECTURE.md`, `docs/DEMO_SCRIPT.md`, and `docs/TEST_CASES.md` for the implementation explanation and presentation plan.

## Important

The indoor route graph is illustrative. Update the nodes, edges and weights to match the actual building layout before presenting it as accurate physical navigation. The current system is a local academic demonstration, not a production parking/payment platform.


## Live billing and separate user workspaces

- Each parked vehicle stores an entry Unix timestamp and a private customer tracking ID.
- The server calculates elapsed time and charges ₹30 per started hour (minimum ₹30).
- The browser timer is a display only; the server timestamp remains authoritative after refresh. The admin table shows the current live charge and countdown to the next ₹30 increment.
- Customers use their private tracking ID to view only their own active parking session.
- Administrators sign in with a PIN and can manage the complete facility.
- Default academic-demo administrator PIN: `246810`. Change it by setting the `PARKSMART_ADMIN_PIN` environment variable before starting the server.
- Customer tracking IDs are generated at allocation and shown once in the administrator's registration confirmation. Give that ID to the customer.

**Security note:** This is a localhost academic demonstration, not a production identity/payment system. The simple in-memory admin session and PIN mechanism should be replaced with salted password hashing, durable sessions, TLS, rate limiting, and database-backed authorization before public deployment.


## Customer live facility overview

The customer portal now includes a public, read-only facility overview:
- All 60 parking bays, grouped by Zone A, B and C, with free/occupied states.
- Live available and occupied totals.
- Waiting queue length and anonymized FIFO positions/request times.
- Queue owner names and registration numbers are not exposed to customers.
- The public endpoint is `GET /api/public/overview`; it exposes only slot states and anonymized queue information.

The browser now avoids sending unnecessary JSON preflight headers on GET requests and does not attach the administrator session header to customer/public requests. This helps prevent browser CORS/preflight issues when the dashboard is opened locally.


## Customer-first home page and self-enrollment

- The first page is now a public customer home page, not the admin login screen.
- Customers see live total/available/occupied spaces, all 60 bays by zone, and an anonymized FIFO waiting queue before registration.
- Customers can self-enroll. If a preferred zone has a free bay, the C backend allocates it and returns a private tracking ID. If all requested spaces are full, the customer is added to the FIFO waiting queue and receives a queue ticket/position.
- The administrator login is a separate button in the top-right corner. The admin can return to the customer home page.
- Tracking IDs are normalized by removing spaces and hyphens before lookup, so an extra separator in a copied ID will not cause a false not-found result.
- Run `START_PARKSMART.bat` from the extracted project root. Do not open an old `G:\Projectrontend\index.html` while running a server executable from a different project copy; use the frontend and backend from the same extracted folder.


## Vehicle checkout and exact parking-bay routing

### Vehicle passing out / checkout
- Admin enters a registration number in the Vehicle Checkout & Final Billing panel.
- The system looks up the active record through the registration BST, calculates elapsed time from the persisted entry timestamp, and shows started-hour billing at ₹30/hour.
- On confirmation, the C backend removes the vehicle from the active singly linked list, deletes its BST registration key and B-Tree numeric ID, and marks the bay free.
- A checkout receipt displays entry time, exit time, duration, billable hours, final charge and released slot.
- `data/history.txt` records entry timestamp, exit timestamp, elapsed seconds and final charge.

### Route parking space
- The Route parking space button appears in the admin vehicle records and in the customer's own active session.
- The C backend models the entrance, lobby, corridors, ramps, zone gates and all 60 individual parking bays as vertices in a weighted graph.
- Dijkstra's algorithm calculates the path from the entrance to the exact allocated bay, such as B-07.
- The displayed graph distances are illustrative model units; replace the sample graph edges/weights with a surveyed building layout before real deployment.


## Customer self-checkout / vehicle passing out

Customers can now use the Vehicle Passing Out & Final Billing panel inside their own tracking portal:
1. Open the portal using their private tracking ID.
2. Select **Calculate final bill** to review their own vehicle, assigned bay, entry timestamp, parking duration, billable hours and estimated amount.
3. Select **Confirm vehicle passing out** to end their own active session.
4. The C backend validates the tracking ID against the active vehicle record, recalculates the final amount server-side, releases the parking bay, deletes the active linked-list/BST/B-Tree records, and returns a checkout receipt.
5. The receipt displays entry and exit timestamps, total duration, billable hours, final amount and released bay.

Customer checkout is scoped to the private tracking ID; customers cannot submit another vehicle's registration number to check it out. Admin checkout remains available separately.


## Public home-page checkout

The public customer home page now has a **Calculate bill & exit parking** section, separate from the customer session tracking page. Customers enter both their vehicle registration number and private tracking ID. The frontend verifies that the registration matches the active session before showing vehicle/owner/slot details, entry timestamp, elapsed duration, billable started hours and estimated amount. On confirmation, the C backend revalidates the tracking ID, calculates the final bill server-side, releases the slot and returns an exit receipt. A real payment gateway is not connected; the application records the calculated amount as the academic checkout/payment confirmation.
