# Data Structures Used in SkyBook

## 1. Vector — flight collection
The program stores the available flight records in `vector<Flight> flights`. A vector keeps records together and supports iteration, updating seat counts, and sorting.

- Access by index: O(1)
- Find a flight by ID in the current implementation: O(n)
- Add at the end (amortized): O(1)
- Sorting: O(n log n)

## 2. Unordered map — booking lookup
Bookings are stored in `unordered_map<string, Booking> bookings`, where the key is the unique PNR. This makes PNR lookup and checking an existing booking fast on average.

- Insert: average O(1)
- Find by PNR: average O(1)
- Worst case for hash operations: O(n)

## 3. Queue — waiting list
Each flight has a `queue<WaitEntry>` waiting list. When a flight has no remaining seats, the new passenger is queued. A passenger is taken from the front when a confirmed booking is cancelled, following FIFO (first in, first out).

- Enqueue: O(1)
- Dequeue: O(1)
- Read front: O(1)

## 4. Sorting and searching
The frontend sorts the list of returned flights by price or calculated duration. Sorting n flights takes O(n log n). Filtering the available flight list checks each flight, O(n).

## 5. Persistence
Active and cancelled booking records are written to `cpp/data/bookings.txt`, so records remain after restarting the server. On startup, the program loads those records and recalculates seat counts.
