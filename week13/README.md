# Week 13: Synchronization

**Make producer and consumer working at the same time**
- The producer puts the number of LOOP in the queue
- The consumer gets the number of LOOP in the queue
- If the queue is full, producer can't put it and if queue is empty, consumer can't get it.
- All produced data must be consumed.
  - Amount of data to be produced is `total_n_iterations` (`argv[1]`) while the capacity of the queue is `capacity` (`argv[2]`).
  - The number of consecutive lines with "get/put" does not have to be equal to the capacity.
