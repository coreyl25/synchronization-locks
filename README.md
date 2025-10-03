# synchronization-locks
# Concurrency Problems - Complete Implementation

## Compilation

### Compile All Programs
```bash
make all
```

### Clean Build Artifacts
```bash
make clean
```

## Running the Programs

### 1. Condition Variables (Problems 1 & 2)

**Problem 1 - Understanding the code:**
```bash
# Basic test(verbose output)
./main-two-cvs-while -p 1 -c 1 -m 1 -l 10 -v
```

**Problem 2 - Different configurations:**
```bash
# Test with buffer size 1
./main-two-cvs-while -p 1 -c 1 -m 1 -l 100

# Test with buffer size 10
./main-two-cvs-while -p 1 -c 1 -m 10 -l 100

# Test with consumer sleep at position c6
./main-two-cvs-while -p 1 -c 1 -m 10 -l 100 -C 0,0,0,0,0,0,1
```

**Options:**
- `-p N` : Number of producer threads
- `-c N` : Number of consumer threads
- `-m N` : Buffer size (max 10)
- `-l N` : Number of loops per thread
- `-v` : Verbose output
- `-C config` : Consumer sleep configuration (comma-separated: before_lock,after_lock,before_check,before_wait,after_wait,before_get,after_get)

### 2. Thread Bugs - Deadlock (Problems 1 & 2)

**Problem 1**
```bash
# Basic run with verbose output
./vector-deadlock -n 2 -l 1 -v
```

**Problem 2**
```bash
# Without deadlock inducement
./vector-deadlock -n 2 -l 100

# With deadlock inducement (may hang!)
./vector-deadlock -n 2 -l 1000 -d

# With timeout protection
timeout 5 ./vector-deadlock -n 2 -l 1000 -d
```

**Options:**
- `-n N` : Number of threads
- `-l N` : Number of loops per thread
- `-v` : Verbose output
- `-d` : Enable deadlock mode (adds delays to increase deadlock probability)

### 3. Locks (Problems 1 & 2)

**Problem 1(Flag-based lock)**
```bash
# Run multiple times to observe race conditions
./test-flag-lock -t 2 -i 1000
./test-flag-lock -t 2 -i 5000
./test-flag-lock -t 4 -i 1000
```

**Problem 2(Test-and-Set lock)**
```bash
# This should always produce correct results
./test-and-set-lock -t 2 -i 1000
./test-and-set-lock -t 4 -i 1000 -v
```

**Options:**
- `-t N` : Number of threads
- `-i N` : Iterations per thread
- `-v` : Verbose output
