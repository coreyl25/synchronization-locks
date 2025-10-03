CC = gcc
CFLAGS = -Wall -Wextra -pthread -O2
LDFLAGS = -pthread

# All executables
TARGETS = main-two-cvs-while vector-deadlock test-flag-lock test-and-set-lock

.PHONY: all clean test

all: $(TARGETS)

# Condition Variables - Problems 1 & 2
main-two-cvs-while: main-two-cvs-while.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Thread Bugs (Deadlock) - Problems 1 & 2
vector-deadlock: vector-deadlock.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Locks - Problems 1 (Flag-based lock)
test-flag-lock: test-flag-lock.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Locks - Problem 2 (Test-and-set lock)
test-and-set-lock: test-and-set-lock.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -f $(TARGETS)

# Test targets
test-cv: main-two-cvs-while
	@echo "=== Testing Condition Variables (Problem 1) ==="
	@echo "\n--- Basic test (1 producer, 1 consumer, buffer=1) ---"
	./main-two-cvs-while -p 1 -c 1 -m 1 -l 10 -v
	@echo "\n--- Test with larger buffer (buffer=10) ---"
	./main-two-cvs-while -p 1 -c 1 -m 10 -l 10 -v
	@echo "\n=== Testing Condition Variables (Problem 2) ==="
	@echo "\n--- Producer/consumer with different configurations ---"
	./main-two-cvs-while -p 1 -c 1 -m 1 -l 100
	./main-two-cvs-while -p 1 -c 1 -m 10 -l 100
	@echo "\n--- With consumer sleep (testing num_full) ---"
	./main-two-cvs-while -p 1 -c 1 -m 10 -l 100 -C 0,0,0,0,0,0,1

test-deadlock: vector-deadlock
	@echo "=== Testing Thread Bugs - Deadlock (Problem 1) ==="
	@echo "\n--- Basic run (2 threads, 1 loop) ---"
	./vector-deadlock -n 2 -l 1 -v
	@echo "\n=== Testing Thread Bugs - Deadlock (Problem 2) ==="
	@echo "\n--- Without deadlock flag ---"
	./vector-deadlock -n 2 -l 100
	@echo "\n--- With deadlock flag (may hang!) ---"
	@echo "Running with timeout (will kill after 5 seconds if deadlocked)..."
	timeout 5 ./vector-deadlock -n 2 -l 1000 -d || echo "DEADLOCK DETECTED (timed out)"

test-locks: test-flag-lock test-and-set-lock
	@echo "=== Testing Locks - Flag-based (Problem 1 & 2) ==="
	@echo "\n--- Testing BROKEN flag lock ---"
	./test-flag-lock -t 2 -i 1000
	@echo "\n--- Multiple runs to show race condition ---"
	./test-flag-lock -t 2 -i 5000
	./test-flag-lock -t 2 -i 5000
	./test-flag-lock -t 2 -i 5000
	@echo "\n=== Testing CORRECT test-and-set lock ==="
	./test-and-set-lock -t 2 -i 1000
	./test-and-set-lock -t 4 -i 1000

test: test-cv test-deadlock test-locks
	@echo "\n=== All tests complete ==="