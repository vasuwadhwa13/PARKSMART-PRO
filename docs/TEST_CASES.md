# PARKSMART PRO — Test Cases

| ID | Action | Expected result |
|---|---|---|
| TC01 | Park first vehicle in Zone A | A-01 allocated; active count increases |
| TC02 | Park same registration again | Duplicate rejected; no second bay allocated |
| TC03 | Fill Zone A with 20 vehicles | A-01…A-20 occupied; Zone A reports full |
| TC04 | Park in Zone B after Zone A is full | Allocation succeeds in B-01; zones are independent |
| TC05 | Fill all three zones | 60 active vehicles; dashboard shows 0 available |
| TC06 | Attempt 61st vehicle | Allocation rejected as selected zone is full |
| TC07 | Exit a vehicle | Linked-list record and BST key removed; B-Tree ID deleted; bay released |
| TC08 | Reuse released bay | Lowest available bay in that same zone is allocated again |
| TC09 | Search registration | BST returns matching active vehicle |
| TC10 | Search active numeric ID | B-Tree membership and Binary Search locate the active ID |
| TC11 | Delete B-Tree IDs in mixed order | Deleted IDs are absent; remaining IDs are still searchable |
| TC12 | Add two waiting vehicles | FIFO order is preserved |
| TC13 | Promote into a full zone | Promotion fails and queue head remains waiting |
| TC14 | Promote into a zone with space | Oldest waiting vehicle receives the next free bay |
| TC15 | Exit in under one hour | Minimum charge is ₹30 |
| TC16 | Exit after 1 hour 10 minutes | Charge is ₹60 (two started hours) |
| TC17 | Restart application | Active records reload from `data/vehicles.txt` |
| TC18 | Request route to A/B/C | Dijkstra returns ordered route steps |

## Recommended B-Tree deletion stress test

Insert IDs 1 through 100, delete all odd IDs, verify that only even IDs remain searchable, then delete the remaining even IDs and verify the tree is empty. The backend B-Tree implementation was checked against this sequence.

## Billing rule

₹30 per started hour, minimum one hour. This is a configurable demonstration tariff, not a real-world tariff.


| TC11 | Park a vehicle | Entry timestamp and private tracking ID are created |
| TC12 | Wait 59 minutes | Minimum/current charge remains ₹30 |
| TC13 | Cross the one-hour boundary | Current charge increments to ₹60 |
| TC14 | Refresh the browser | Timer and charge continue from persisted entry timestamp |
| TC15 | Customer enters valid tracking ID | Only that customer's active session is returned |
| TC16 | Customer enters invalid tracking ID | Access is denied with a not-found response |
| TC17 | Admin uses wrong PIN | Admin login is rejected |
| TC18 | Admin uses correct PIN | Admin management dashboard is accessible |


| TC19 | Open customer home page without admin login | Public overview loads first and admin login stays in top-right corner |
| TC20 | Refresh customer home | Live totals, all 60 bays and anonymized queue refresh |
| TC21 | Customer registers with free slot | Slot is allocated and private tracking ID is issued |
| TC22 | Customer registers when all zones are full | Vehicle is added to FIFO queue and queue ticket/position is returned |
| TC23 | Customer enters tracking ID with extra hyphen | Tracking ID is normalized and active vehicle is found |
| TC24 | Customer returns from tracking page | Customer home page is displayed again |


| TC19 | Admin looks up a vehicle in checkout | Shows original entry timestamp, live duration and rounded hourly estimate |
| TC20 | Admin confirms vehicle checkout | Final receipt contains entry/exit timestamps, duration, bill and released bay |
| TC21 | Vehicle exits | Linked-list node, BST key and B-Tree ID are deleted; slot becomes available |
| TC22 | Customer opens Route parking space | Dijkstra route ends at the customer's exact assigned bay |
| TC23 | Route to a bay in each zone | Graph path includes correct floor/ramp and exact bay vertex |
| TC24 | Inspect exit history | Entry time, exit time, elapsed seconds and final charge are persisted |
