# 1
```cpp
#include <mpi.h>
#include <iostream>
#include <vector>
#include <random>
#include <string>
#include <iomanip>
#include <cstdint>
#include <limits>

// Usage:
//   MPI_1 <vectorSize> <mode> [seed]
//   mode: min | max
//
// Example:
//   mpiexec -n 4 ./MPI_1 1000000 min 12345

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int worldSize = 1;
    int worldRank = 0;
    MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    MPI_Comm_rank(MPI_COMM_WORLD, &worldRank);

    if (argc < 3) {
        if (worldRank == 0) {
            std::cerr << "Usage: " << argv[0] << " <vectorSize> <mode> [seed]\n";
        }
        MPI_Finalize();
        return 1;
    }

    const std::size_t vectorSize = static_cast<std::size_t>(std::stoull(argv[1]));
    const std::string mode = argv[2];
    const unsigned int seed = (argc >= 4) ? static_cast<unsigned int>(std::stoul(argv[3])) : 123456u;

    if (vectorSize == 0) {
        if (worldRank == 0) std::cerr << "vectorSize must be > 0\n";
        MPI_Finalize();
        return 2;
    }

    const bool wantMin = (mode == "min");
    const bool wantMax = (mode == "max");
    if (!wantMin && !wantMax) {
        if (worldRank == 0) std::cerr << "Unknown mode: " << mode << " (use min|max)\n";
        MPI_Finalize();
        return 3;
    }

    std::vector<double> fullVector;
    if (worldRank == 0) {
        fullVector.resize(vectorSize);
        std::mt19937_64 generator(static_cast<unsigned long long>(seed));
        std::uniform_real_distribution<double> distribution(0.0, 1.0e6);
        for (std::size_t i = 0; i < vectorSize; ++i) fullVector[i] = distribution(generator);
    }

    const std::size_t base = vectorSize / static_cast<std::size_t>(worldSize);
    const int remainder = static_cast<int>(vectorSize % static_cast<std::size_t>(worldSize));

    std::vector<int> sendCounts(worldSize);
    std::vector<int> displacements(worldSize);
    if (worldRank == 0) {
        std::size_t offset = 0;
        for (int p = 0; p < worldSize; ++p) {
            std::size_t rowsForP = base + (p < remainder ? 1u : 0u);
            sendCounts[p] = static_cast<int>(rowsForP);
            displacements[p] = static_cast<int>(offset);
            offset += rowsForP;
        }
    }

    MPI_Bcast(sendCounts.data(), worldSize, MPI_INT, 0, MPI_COMM_WORLD);

    const int localCount = sendCounts[worldRank];
    std::vector<double> localBuffer(static_cast<std::size_t>(localCount));

    MPI_Barrier(MPI_COMM_WORLD);
    const double timeStart = MPI_Wtime();

    MPI_Scatterv(
        (worldRank == 0 ? fullVector.data() : nullptr),
        (worldRank == 0 ? sendCounts.data() : nullptr),
        (worldRank == 0 ? displacements.data() : nullptr),
        MPI_DOUBLE,
        (localCount > 0 ? localBuffer.data() : nullptr),
        localCount,
        MPI_DOUBLE,
        0,
        MPI_COMM_WORLD
    );

    double localResult;
    if (localCount == 0) {
        localResult = wantMin ? std::numeric_limits<double>::max() : std::numeric_limits<double>::lowest();
    }
    else {
        localResult = localBuffer[0];
        for (int i = 1; i < localCount; ++i) {
            const double val = localBuffer[static_cast<std::size_t>(i)];
            if (wantMin) {
                if (val < localResult) localResult = val;
            }
            else {
                if (val > localResult) localResult = val;
            }
        }
    }

    double globalResult = 0.0;
    if (wantMin) {
        MPI_Reduce(&localResult, &globalResult, 1, MPI_DOUBLE, MPI_MIN, 0, MPI_COMM_WORLD);
    }
    else {
        MPI_Reduce(&localResult, &globalResult, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    }

    MPI_Barrier(MPI_COMM_WORLD);
    const double timeEnd = MPI_Wtime();
    const double timeSeconds = timeEnd - timeStart;

    if (worldRank == 0) {
        std::cout << vectorSize << "," << worldSize << "," << mode << "," << std::fixed << std::setprecision(6) << timeSeconds << "," << globalResult << std::endl;
    }

    MPI_Finalize();
    return 0;
}
```

---

# 2
```cpp
#include <mpi.h>
#include <iostream>
#include <vector>
#include <random>
#include <string>
#include <iomanip>
#include <cstdint>

// Usage:
//   MPI_2 <problemSize> [seed]
//
// Example:
//   mpiexec -n 4 ./MPI_2 10000000 12345

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int numProcesses = 1;
    int processRank = 0;
    MPI_Comm_size(MPI_COMM_WORLD, &numProcesses);
    MPI_Comm_rank(MPI_COMM_WORLD, &processRank);

    if (argc < 2) {
        if (processRank == 0) {
            std::cerr << "Usage: " << argv[0] << " <problemSize> [seed]\n";
        }
        MPI_Finalize();
        return 1;
    }

    const std::size_t problemSize = static_cast<std::size_t>(std::stoull(argv[1]));
    const unsigned int seed = (argc >= 3) ? static_cast<unsigned int>(std::stoul(argv[2])) : 123456u;

    if (problemSize == 0) {
        if (processRank == 0) std::cerr << "problemSize must be > 0\n";
        MPI_Finalize();
        return 2;
    }

    std::vector<double> fullA;
    std::vector<double> fullB;
    if (processRank == 0) {
        fullA.resize(problemSize);
        fullB.resize(problemSize);
        std::mt19937_64 generator(static_cast<unsigned long long>(seed));
        std::uniform_real_distribution<double> distribution(0.0, 1.0);
        for (std::size_t i = 0; i < problemSize; ++i) {
            fullA[i] = distribution(generator);
            fullB[i] = distribution(generator);
        }
    }

    const std::size_t base = problemSize / static_cast<std::size_t>(numProcesses);
    const int remainder = static_cast<int>(problemSize % static_cast<std::size_t>(numProcesses));

    std::vector<int> sendCounts(numProcesses), displacements(numProcesses);
    if (processRank == 0) {
        std::size_t offset = 0;
        for (int p = 0; p < numProcesses; ++p) {
            std::size_t countForP = base + (p < remainder ? 1u : 0u);
            sendCounts[p] = static_cast<int>(countForP);
            displacements[p] = static_cast<int>(offset);
            offset += countForP;
        }
    }

    MPI_Bcast(sendCounts.data(), numProcesses, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(displacements.data(), numProcesses, MPI_INT, 0, MPI_COMM_WORLD);

    const int localCount = sendCounts[processRank];
    std::vector<double> localA(static_cast<std::size_t>(localCount));
    std::vector<double> localB(static_cast<std::size_t>(localCount));

    MPI_Barrier(MPI_COMM_WORLD);
    const double timeStart = MPI_Wtime();

    MPI_Scatterv(
        (processRank == 0 ? fullA.data() : nullptr),
        (processRank == 0 ? sendCounts.data() : nullptr),
        (processRank == 0 ? displacements.data() : nullptr),
        MPI_DOUBLE,
        (localCount > 0 ? localA.data() : nullptr),
        localCount,
        MPI_DOUBLE,
        0,
        MPI_COMM_WORLD
    );

    MPI_Scatterv(
        (processRank == 0 ? fullB.data() : nullptr),
        (processRank == 0 ? sendCounts.data() : nullptr),
        (processRank == 0 ? displacements.data() : nullptr),
        MPI_DOUBLE,
        (localCount > 0 ? localB.data() : nullptr),
        localCount,
        MPI_DOUBLE,
        0,
        MPI_COMM_WORLD
    );

    double localDot = 0.0;
    for (int i = 0; i < localCount; ++i) {
        localDot += localA[static_cast<std::size_t>(i)] * localB[static_cast<std::size_t>(i)];
    }

    double globalDot = 0.0;
    MPI_Reduce(&localDot, &globalDot, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    MPI_Barrier(MPI_COMM_WORLD);
    const double timeEnd = MPI_Wtime();
    const double timeSeconds = timeEnd - timeStart;

    if (processRank == 0) {
        std::cout << problemSize << "," << numProcesses << "," << std::fixed << std::setprecision(6)
            << timeSeconds << "," << globalDot << std::endl;
    }

    MPI_Finalize();
    return 0;
}
```

---

# 3
```cpp
#include <mpi.h>
#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <cstdlib>
#include <algorithm>
#include <cstdint>

// Usage:
//   MPI_3 <messageSizeBytes> [numIterations]
//
// Example:
//   mpiexec -n 2 ./MPI_3 1024 10000

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int worldSize = 1;
    int worldRank = 0;
    MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    MPI_Comm_rank(MPI_COMM_WORLD, &worldRank);

    if (argc < 2) {
        if (worldRank == 0) {
            std::cerr << "Usage: " << argv[0] << " <messageSizeBytes> [numIterations]\n";
        }
        MPI_Finalize();
        return 1;
    }

    const std::int64_t messageSizeBytes = static_cast<std::int64_t>(std::stoll(argv[1]));
    const std::int64_t messageSizeSafe = (messageSizeBytes < 0) ? 0 : messageSizeBytes;

    int numIterations = 1000;
    if (argc >= 3) {
        numIterations = std::max(1, std::atoi(argv[2]));
    }
    else {
        if (messageSizeSafe <= 64) numIterations = 20000;
        else if (messageSizeSafe <= 1024) numIterations = 5000;
        else if (messageSizeSafe <= 65536) numIterations = 2000;
        else if (messageSizeSafe <= 524288) numIterations = 500;
        else if (messageSizeSafe <= 2097152) numIterations = 200;
        else numIterations = 50;
    }

    if (worldSize != 2) {
        if (worldRank == 0) {
            std::cerr << "MPI_3 requires exactly 2 MPI processes. Current worldSize=" << worldSize << std::endl;
        }
        MPI_Finalize();
        return 2;
    }

    const std::size_t bufferSize = static_cast<std::size_t>(messageSizeSafe);
    std::vector<char> sendBuffer(bufferSize, 'x');
    std::vector<char> recvBuffer(bufferSize, 0);

    // Warm-up
    const int warmUpIterations = std::min(10, numIterations);
    MPI_Barrier(MPI_COMM_WORLD);
    for (int iter = 0; iter < warmUpIterations; ++iter) {
        if (worldRank == 0) {
            MPI_Send(sendBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, 1, 100, MPI_COMM_WORLD);
            MPI_Recv(recvBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, 1, 101, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
        else {
            MPI_Recv(recvBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, 0, 100, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            MPI_Send(sendBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, 0, 101, MPI_COMM_WORLD);
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    const double timeStart = MPI_Wtime();

    for (int iter = 0; iter < numIterations; ++iter) {
        if (worldRank == 0) {
            MPI_Send(sendBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, 1, 100, MPI_COMM_WORLD);
            MPI_Recv(recvBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, 1, 101, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
        else {
            MPI_Recv(recvBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, 0, 100, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            MPI_Send(sendBuffer.data(), static_cast<int>(bufferSize), MPI_CHAR, 0, 101, MPI_COMM_WORLD);
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    const double timeEnd = MPI_Wtime();

    const double totalTimeSeconds = timeEnd - timeStart;
    const double avgRoundTripSeconds = totalTimeSeconds / static_cast<double>(numIterations);

    double bandwidthBytesPerSec = 0.0;
    if (avgRoundTripSeconds > 0.0) {
        // one round-trip sends messageSize bytes twice -> estimate one-way bandwidth = messageSize / (RTT/2)
        bandwidthBytesPerSec = (bufferSize > 0) ? static_cast<double>(bufferSize) / (avgRoundTripSeconds * 0.5) : 0.0;
    }

    if (worldRank == 0) {
        std::cout << bufferSize << "," << worldSize << "," << numIterations << ","
            << std::fixed << std::setprecision(6) << totalTimeSeconds << ","
            << std::fixed << std::setprecision(9) << avgRoundTripSeconds << ","
            << std::fixed << std::setprecision(3) << bandwidthBytesPerSec << std::endl;
    }

    MPI_Finalize();
    return 0;
}
```

---

# 4
```cpp
#include <mpi.h>
#include <iostream>
#include <vector>
#include <random>
#include <string>
#include <chrono>
#include <iomanip>
#include <cmath>
#include <numeric>
#include <cstddef>

// Two matrix-multiplication algorithms with MPI:
// blockRow : simple row-block distribution (scatter rows of A, broadcast B)
// cannon   : Cannon's algorithm on q x q process grid (q^2 == numProcesses)
//
// Usage:
//   MPI_4 <matrixSize> <mode> [seed]
//   modes: blockRow | cannon

static void multiplyAddBlock(const double* blockA, const double* blockB, double* blockC, int blockSize) {
    for (int i = 0; i < blockSize; ++i) {
        const int rowOffsetI = i * blockSize;
        for (int k = 0; k < blockSize; ++k) {
            const double aVal = blockA[rowOffsetI + k];
            const int bRowOffset = k * blockSize;
            for (int j = 0; j < blockSize; ++j) {
                blockC[rowOffsetI + j] += aVal * blockB[bRowOffset + j];
            }
        }
    }
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int worldSize = 1, worldRank = 0;
    MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    MPI_Comm_rank(MPI_COMM_WORLD, &worldRank);

    if (argc < 3) {
        if (worldRank == 0) {
            std::cerr << "Usage: " << argv[0] << " <matrixSize> <mode> [seed]\n";
            std::cerr << "mode: blockRow | cannon\n";
        }
        MPI_Finalize();
        return 1;
    }

    const std::size_t matrixSize = static_cast<std::size_t>(std::stoull(argv[1]));
    std::string modeRequested = argv[2];
    const unsigned int seed = (argc >= 4) ? static_cast<unsigned int>(std::stoul(argv[3])) : 123456u;

    if (matrixSize == 0) {
        if (worldRank == 0) std::cerr << "matrixSize must be > 0\n";
        MPI_Finalize();
        return 2;
    }

    std::string mode = modeRequested;
    int q = 0;
    if (modeRequested == "cannon") {
        const double sqrtP = std::sqrt(static_cast<double>(worldSize));
        q = static_cast<int>(std::floor(sqrtP + 0.5));
        if (q * q != worldSize || (matrixSize % static_cast<std::size_t>(q)) != 0) {
            if (worldRank == 0) {
                std::cerr << "Cannon conditions not met (need numProcesses to be a perfect square and matrixSize % sqrtP == 0). Falling back to blockRow.\n";
            }
            mode = "blockRow";
        }
    }

    std::vector<double> fullA;
    std::vector<double> fullB;
    if (worldRank == 0) {
        fullA.assign(matrixSize * matrixSize, 0.0);
        fullB.assign(matrixSize * matrixSize, 0.0);
        std::mt19937_64 generator(static_cast<unsigned long long>(seed));
        std::uniform_real_distribution<double> distribution(0.0, 1.0);
        for (std::size_t i = 0; i < matrixSize; ++i) {
            const std::size_t rowOff = i * matrixSize;
            for (std::size_t j = 0; j < matrixSize; ++j) {
                fullA[rowOff + j] = distribution(generator);
                fullB[rowOff + j] = distribution(generator);
            }
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    const double timeStart = MPI_Wtime();

    std::vector<double> localC;
    double elapsedSeconds = 0.0;

    if (mode == "blockRow") {
        const std::size_t baseRows = matrixSize / static_cast<std::size_t>(worldSize);
        const int remainder = static_cast<int>(matrixSize % static_cast<std::size_t>(worldSize));
        const int localRows = static_cast<int>(baseRows + (worldRank < remainder ? 1u : 0u));

        std::vector<int> sendCounts(worldSize), displacements(worldSize);
        if (worldRank == 0) {
            std::size_t offsetRows = 0;
            for (int p = 0; p < worldSize; ++p) {
                std::size_t rowsForP = baseRows + (p < remainder ? 1u : 0u);
                sendCounts[p] = static_cast<int>(rowsForP * matrixSize);
                displacements[p] = static_cast<int>(offsetRows * matrixSize);
                offsetRows += rowsForP;
            }
        }

        std::vector<double> localA(static_cast<std::size_t>(localRows) * matrixSize);
        std::vector<double> localB(matrixSize * matrixSize);

        MPI_Scatterv(
            (worldRank == 0 ? fullA.data() : nullptr),
            (worldRank == 0 ? sendCounts.data() : nullptr),
            (worldRank == 0 ? displacements.data() : nullptr),
            MPI_DOUBLE,
            (localRows > 0 ? localA.data() : nullptr),
            localRows * static_cast<int>(matrixSize),
            MPI_DOUBLE,
            0,
            MPI_COMM_WORLD
        );

        MPI_Bcast((worldRank == 0 ? fullB.data() : localB.data()), static_cast<int>(matrixSize * matrixSize), MPI_DOUBLE, 0, MPI_COMM_WORLD);
        const double* bData = (worldRank == 0 ? fullB.data() : localB.data());

        localC.assign(static_cast<std::size_t>(localRows) * matrixSize, 0.0);
        for (int i = 0; i < localRows; ++i) {
            const std::size_t aRowOff = static_cast<std::size_t>(i) * matrixSize;
            const std::size_t cRowOff = static_cast<std::size_t>(i) * matrixSize;
            for (std::size_t k = 0; k < matrixSize; ++k) {
                const double aVal = localA[aRowOff + k];
                const std::size_t bRowOff = k * matrixSize;
                for (std::size_t j = 0; j < matrixSize; ++j) {
                    localC[cRowOff + j] += aVal * bData[bRowOff + j];
                }
            }
        }

        std::vector<int> recvCounts(worldSize), recvDispls(worldSize);
        if (worldRank == 0) {
            std::size_t offsetRows = 0;
            for (int p = 0; p < worldSize; ++p) {
                std::size_t rowsForP = baseRows + (p < remainder ? 1u : 0u);
                recvCounts[p] = static_cast<int>(rowsForP * matrixSize);
                recvDispls[p] = static_cast<int>(offsetRows * matrixSize);
                offsetRows += rowsForP;
            }
        }

        std::vector<double> fullC;
        if (worldRank == 0) fullC.assign(matrixSize * matrixSize, 0.0);

        MPI_Gatherv(
            (localC.empty() ? nullptr : localC.data()),
            static_cast<int>(localC.size()),
            MPI_DOUBLE,
            (worldRank == 0 ? fullC.data() : nullptr),
            (worldRank == 0 ? recvCounts.data() : nullptr),
            (worldRank == 0 ? recvDispls.data() : nullptr),
            MPI_DOUBLE,
            0,
            MPI_COMM_WORLD
        );

        MPI_Barrier(MPI_COMM_WORLD);
        elapsedSeconds = MPI_Wtime() - timeStart;

        if (worldRank == 0) {
            double checksum = 0.0;
            for (double v : fullC) checksum += v;
            std::cout << matrixSize << "," << worldSize << "," << "blockRow" << "," << std::fixed << std::setprecision(6) << elapsedSeconds << "," << std::setprecision(12) << checksum << std::endl;
        }
    }
    else if (mode == "cannon") {
        q = static_cast<int>(std::floor(std::sqrt(static_cast<double>(worldSize)) + 0.5));
        const int blockSizeInt = static_cast<int>(matrixSize / static_cast<std::size_t>(q));
        const std::size_t blockSize = static_cast<std::size_t>(blockSizeInt);

        int dims[2] = { q, q };
        int periods[2] = { 1, 1 };
        MPI_Comm cartComm;
        MPI_Cart_create(MPI_COMM_WORLD, 2, dims, periods, 1, &cartComm);

        int myCoords[2];
        MPI_Cart_coords(cartComm, worldRank, 2, myCoords);
        const int myRow = myCoords[0], myCol = myCoords[1];

        std::vector<double> localAblock(blockSize * blockSize);
        std::vector<double> localBblock(blockSize * blockSize);
        localC.assign(blockSize * blockSize, 0.0);

        if (worldRank == 0) {
            for (int p = 0; p < worldSize; ++p) {
                int coords[2];
                MPI_Cart_coords(cartComm, p, 2, coords);
                const int prow = coords[0], pcol = coords[1];
                const std::size_t rowStart = static_cast<std::size_t>(prow) * blockSize;
                const std::size_t colStart = static_cast<std::size_t>(pcol) * blockSize;

                std::vector<double> packA(blockSize * blockSize);
                std::vector<double> packB(blockSize * blockSize);

                for (int bi = 0; bi < blockSizeInt; ++bi) {
                    const std::size_t srcOffA = (rowStart + static_cast<std::size_t>(bi)) * matrixSize + colStart;
                    for (int bj = 0; bj < blockSizeInt; ++bj) {
                        packA[static_cast<std::size_t>(bi) * blockSize + static_cast<std::size_t>(bj)] = fullA[srcOffA + static_cast<std::size_t>(bj)];
                    }
                }
                for (int bi = 0; bi < blockSizeInt; ++bi) {
                    const std::size_t srcOffB = (rowStart + static_cast<std::size_t>(bi)) * matrixSize + colStart;
                    for (int bj = 0; bj < blockSizeInt; ++bj) {
                        packB[static_cast<std::size_t>(bi) * blockSize + static_cast<std::size_t>(bj)] = fullB[srcOffB + static_cast<std::size_t>(bj)];
                    }
                }

                if (p == 0) {
                    localAblock = std::move(packA);
                    localBblock = std::move(packB);
                }
                else {
                    MPI_Send(packA.data(), blockSizeInt * blockSizeInt, MPI_DOUBLE, p, 17, cartComm);
                    MPI_Send(packB.data(), blockSizeInt * blockSizeInt, MPI_DOUBLE, p, 19, cartComm);
                }
            }
        }
        else {
            MPI_Recv(localAblock.data(), blockSizeInt * blockSizeInt, MPI_DOUBLE, 0, 17, cartComm, MPI_STATUS_IGNORE);
            MPI_Recv(localBblock.data(), blockSizeInt * blockSizeInt, MPI_DOUBLE, 0, 19, cartComm, MPI_STATUS_IGNORE);
        }

        for (int s = 0; s < myRow; ++s) {
            int srcRank, dstRank;
            MPI_Cart_shift(cartComm, 1, 1, &srcRank, &dstRank);
            MPI_Sendrecv_replace(localAblock.data(), blockSizeInt * blockSizeInt, MPI_DOUBLE, dstRank, 31, srcRank, 31, cartComm, MPI_STATUS_IGNORE);
        }
        for (int s = 0; s < myCol; ++s) {
            int srcRank, dstRank;
            MPI_Cart_shift(cartComm, 0, 1, &srcRank, &dstRank);
            MPI_Sendrecv_replace(localBblock.data(), blockSizeInt * blockSizeInt, MPI_DOUBLE, dstRank, 33, srcRank, 33, cartComm, MPI_STATUS_IGNORE);
        }

        for (int iter = 0; iter < q; ++iter) {
            multiplyAddBlock(localAblock.data(), localBblock.data(), localC.data(), blockSizeInt);

            int srcA, dstA;
            MPI_Cart_shift(cartComm, 1, -1, &srcA, &dstA);
            MPI_Sendrecv_replace(localAblock.data(), blockSizeInt * blockSizeInt, MPI_DOUBLE, dstA, 41, srcA, 41, cartComm, MPI_STATUS_IGNORE);

            int srcB, dstB;
            MPI_Cart_shift(cartComm, 0, -1, &srcB, &dstB);
            MPI_Sendrecv_replace(localBblock.data(), blockSizeInt * blockSizeInt, MPI_DOUBLE, dstB, 43, srcB, 43, cartComm, MPI_STATUS_IGNORE);
        }

        if (worldRank == 0) {
            std::vector<double> fullC(matrixSize * matrixSize, 0.0);

            {
                const int prow = 0, pcol = 0;
                const std::size_t destRowStart = static_cast<std::size_t>(prow) * blockSize;
                const std::size_t destColStart = static_cast<std::size_t>(pcol) * blockSize;
                for (int bi = 0; bi < blockSizeInt; ++bi) {
                    const std::size_t dstOff = (destRowStart + static_cast<std::size_t>(bi)) * matrixSize + destColStart;
                    for (int bj = 0; bj < blockSizeInt; ++bj) {
                        fullC[dstOff + static_cast<std::size_t>(bj)] = localC[static_cast<std::size_t>(bi) * blockSize + static_cast<std::size_t>(bj)];
                    }
                }
            }

            for (int p = 1; p < worldSize; ++p) {
                int coords[2];
                MPI_Cart_coords(cartComm, p, 2, coords);
                const int prow = coords[0], pcol = coords[1];
                const std::size_t destRowStart = static_cast<std::size_t>(prow) * blockSize;
                const std::size_t destColStart = static_cast<std::size_t>(pcol) * blockSize;
                std::vector<double> recvBlock(blockSize * blockSize);
                MPI_Recv(recvBlock.data(), blockSizeInt * blockSizeInt, MPI_DOUBLE, p, 51, cartComm, MPI_STATUS_IGNORE);
                for (int bi = 0; bi < blockSizeInt; ++bi) {
                    const std::size_t dstOff = (destRowStart + static_cast<std::size_t>(bi)) * matrixSize + destColStart;
                    for (int bj = 0; bj < blockSizeInt; ++bj) {
                        fullC[dstOff + static_cast<std::size_t>(bj)] = recvBlock[static_cast<std::size_t>(bi) * blockSize + static_cast<std::size_t>(bj)];
                    }
                }
            }

            MPI_Barrier(MPI_COMM_WORLD);
            elapsedSeconds = MPI_Wtime() - timeStart;

            double checksum = 0.0;
            for (double v : fullC) checksum += v;
            std::cout << matrixSize << "," << worldSize << "," << "cannon" << "," << std::fixed << std::setprecision(6) << elapsedSeconds << "," << std::setprecision(12) << checksum << std::endl;
        }
        else {
            MPI_Send(localC.data(), blockSizeInt * blockSizeInt, MPI_DOUBLE, 0, 51, cartComm);
            MPI_Barrier(MPI_COMM_WORLD);
        }

        MPI_Comm_free(&cartComm);
    }

    MPI_Finalize();
    return 0;
}
```

---

# 5
```cpp
#include <mpi.h>
#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <thread>
#include <iomanip>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <cstdint>

// Usage:
//   MPI_5 <messageSizeBytes> <numMessages> <computeMicroseconds> <numIterations> [computeMode]
//   computeMode: sleep | busy (default sleep)

static void busyWaitMicroseconds(long long microseconds) {
    if (microseconds <= 0)
        return;
    const auto t0 = std::chrono::high_resolution_clock::now();
    while (true) {
        const auto t1 = std::chrono::high_resolution_clock::now();
        const long long elapsed = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
        if (elapsed >= microseconds)
            break;
        volatile double sink = std::sin(static_cast<double>(elapsed));
        (void)sink;
    }
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int worldSize = 1;
    int worldRank = 0;
    MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    MPI_Comm_rank(MPI_COMM_WORLD, &worldRank);

    if (argc < 5) {
        if (worldRank == 0) {
            std::cerr << "Usage: " << argv[0] << " <messageSizeBytes> <numMessages> <computeMicroseconds> <numIterations> [computeMode]\n";
            std::cerr << "computeMode: sleep | busy (default sleep)\n";
        }
        MPI_Finalize();
        return 1;
    }

    const std::int64_t messageSizeSigned = std::stoll(argv[1]);
    const std::size_t messageSize = static_cast<std::size_t>(messageSizeSigned < 0 ? 0 : messageSizeSigned);

    const int numMessages = std::max(0, std::atoi(argv[2]));
    const long long computeMicroseconds = std::stoll(argv[3]);
    const int numIterations = std::max(1, std::atoi(argv[4]));
    const std::string computeMode = (argc >= 6) ? argv[5] : "sleep";

    std::vector<char> sendBuffer(messageSize, 'x');
    std::vector<char> recvBuffer(messageSize, 0);

    const int messageSizeInt = (messageSize > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        ? std::numeric_limits<int>::max()
        : static_cast<int>(messageSize);

    const int destRank = (worldSize > 0) ? ((worldRank + 1) % worldSize) : 0;
    const int srcRank = (worldSize > 0) ? ((worldRank - 1 + worldSize) % worldSize) : 0;
    const int tagBase = 1000;

    // Warm-up
    MPI_Barrier(MPI_COMM_WORLD);
    const int warmUpIters = std::min(10, numIterations);
    for (int wi = 0; wi < warmUpIters; ++wi) {
        if (worldSize > 1 && messageSize > 0 && numMessages > 0) {
            for (int m = 0; m < numMessages; ++m) {
                const int tag = tagBase + ((wi + m) & 0x7fff);
                MPI_Sendrecv(
                    sendBuffer.data(), messageSizeInt, MPI_CHAR, destRank, tag,
                    recvBuffer.data(), messageSizeInt, MPI_CHAR, srcRank, tag,
                    MPI_COMM_WORLD, MPI_STATUS_IGNORE
                );
            }
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    const double timeStart = MPI_Wtime();

    for (int iter = 0; iter < numIterations; ++iter) {
        if (computeMicroseconds > 0) {
            if (computeMode == "busy") {
                busyWaitMicroseconds(computeMicroseconds);
            }
            else {
                std::this_thread::sleep_for(std::chrono::microseconds(computeMicroseconds));
            }
        }

        if (worldSize > 1 && messageSize > 0 && numMessages > 0) {
            for (int m = 0; m < numMessages; ++m) {
                const int tag = tagBase + ((iter + m) & 0x7fff);
                MPI_Sendrecv(
                    sendBuffer.data(), messageSizeInt, MPI_CHAR, destRank, tag,
                    recvBuffer.data(), messageSizeInt, MPI_CHAR, srcRank, tag,
                    MPI_COMM_WORLD, MPI_STATUS_IGNORE
                );
            }
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    const double timeEnd = MPI_Wtime();

    const double totalTimeSeconds = timeEnd - timeStart;
    const double avgTimePerIteration = totalTimeSeconds / static_cast<double>(numIterations);
    const double totalBytesSentPerProcess = static_cast<double>(messageSize) * static_cast<double>(numMessages) * static_cast<double>(numIterations);
    const double bandwidthBytesPerSec = (totalTimeSeconds > 0.0) ? (totalBytesSentPerProcess / totalTimeSeconds) : 0.0;

    if (worldRank == 0) {
        std::cout << messageSize << "," << numMessages << "," << computeMicroseconds << "," << numIterations << ","
            << worldSize << "," << std::fixed << std::setprecision(6) << totalTimeSeconds << ","
            << std::fixed << std::setprecision(9) << avgTimePerIteration << ","
            << std::fixed << std::setprecision(3) << bandwidthBytesPerSec << std::endl;
    }

    MPI_Finalize();
    return 0;
}
```

---

# 6
```cpp
#include <mpi.h>
#include <iostream>
#include <vector>
#include <random>
#include <string>
#include <iomanip>
#include <algorithm>
#include <cstring>
#include <climits>
#include <new>
#include <cstddef>
#include <cstdint>

// Modes:
//   collective  : MPI_Scatterv(A) + MPI_Bcast(B)
//   manual_std  : MPI_Send / MPI_Irecv
//   manual_ssend: MPI_Ssend / MPI_Irecv
//   manual_bsend: MPI_Bsend / MPI_Irecv (root attaches buffer)
//   manual_rsend: MPI_Rsend / MPI_Irecv (receives must be posted before sends)
//
// Usage:
//   MPI_6 <matrixSize> <sendMode> [seed]
// Example:
//   mpiexec -n 4 ./MPI_6 512 manual_ssend 12345

using std::size_t;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int worldSize = 1;
    int worldRank = 0;
    MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    MPI_Comm_rank(MPI_COMM_WORLD, &worldRank);

    if (argc < 3) {
        if (worldRank == 0) {
            std::cerr << "Usage: " << argv[0] << " <matrixSize> <sendMode> [seed]\n";
            std::cerr << "sendMode: collective | manual_std | manual_ssend | manual_bsend | manual_rsend\n";
        }
        MPI_Finalize();
        return 1;
    }

    const std::int64_t matrixSizeSigned = std::stoll(argv[1]);
    const size_t matrixSize = static_cast<size_t>(matrixSizeSigned);
    const std::string sendMode = argv[2];
    const unsigned int seed = (argc >= 4) ? static_cast<unsigned int>(std::stoul(argv[3])) : 123456u;

    if (matrixSize == 0) {
        if (worldRank == 0)
            std::cerr << "matrixSize must be > 0\n";
        MPI_Finalize();
        return 2;
    }

    std::vector<double> fullA;
    std::vector<double> fullB;
    if (worldRank == 0) {
        fullA.assign(matrixSize * matrixSize, 0.0);
        fullB.assign(matrixSize * matrixSize, 0.0);
        std::mt19937_64 generator(static_cast<unsigned long long>(seed));
        std::uniform_real_distribution<double> distribution(0.0, 1.0);
        for (size_t i = 0; i < matrixSize; ++i) {
            const size_t rowOff = i * matrixSize;
            for (size_t j = 0; j < matrixSize; ++j) {
                fullA[rowOff + j] = distribution(generator);
                fullB[rowOff + j] = distribution(generator);
            }
        }
    }

    const size_t baseRows = matrixSize / static_cast<size_t>(worldSize);
    const int remainder = static_cast<int>(matrixSize % static_cast<size_t>(worldSize));

    std::vector<int> sendCounts(worldSize, 0);
    std::vector<int> displacements(worldSize, 0);
    if (worldRank == 0) {
        size_t offset = 0;
        for (int p = 0; p < worldSize; ++p) {
            const size_t rowsForP = baseRows + (p < remainder ? 1u : 0u);
            sendCounts[p] = static_cast<int>(rowsForP * matrixSize);
            displacements[p] = static_cast<int>(offset * matrixSize);
            offset += rowsForP;
        }
    }

    MPI_Bcast(sendCounts.data(), worldSize, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(displacements.data(), worldSize, MPI_INT, 0, MPI_COMM_WORLD);

    const int localCount = sendCounts[worldRank];
    const int matrixElemsInt = static_cast<int>(matrixSize * matrixSize);
    const int localRows = (matrixSize == 0) ? 0 : (localCount / static_cast<int>(matrixSize));

    std::vector<double> localA(static_cast<size_t>(std::max(0, localCount)));
    std::vector<double> localB(static_cast<size_t>(matrixSize * matrixSize));

    MPI_Barrier(MPI_COMM_WORLD);
    const double timeStart = MPI_Wtime();

    if (sendMode == "collective") {
        MPI_Scatterv(
            (worldRank == 0 ? fullA.data() : nullptr),
            (worldRank == 0 ? sendCounts.data() : nullptr),
            (worldRank == 0 ? displacements.data() : nullptr),
            MPI_DOUBLE,
            (localCount > 0 ? localA.data() : nullptr),
            localCount,
            MPI_DOUBLE,
            0,
            MPI_COMM_WORLD
        );

        MPI_Bcast((worldRank == 0 ? fullB.data() : localB.data()), matrixElemsInt, MPI_DOUBLE, 0, MPI_COMM_WORLD);

        if (worldRank == 0) {
            std::copy(fullB.begin(), fullB.end(), localB.begin());
        }
    }
    else {
        MPI_Request recvRequestA = MPI_REQUEST_NULL;
        MPI_Request recvRequestB = MPI_REQUEST_NULL;

        if (localCount > 0 && worldRank != 0) {
            MPI_Irecv(localA.data(), localCount, MPI_DOUBLE, 0, 101, MPI_COMM_WORLD, &recvRequestA);
        }
        if (worldRank != 0) {
            MPI_Irecv(localB.data(), matrixElemsInt, MPI_DOUBLE, 0, 102, MPI_COMM_WORLD, &recvRequestB);
        }

        char* bsendBuffer = nullptr;
        int bsendBufferSize = 0;
        if (sendMode == "manual_bsend" && worldRank == 0) {
            const long long bytesPerDouble = static_cast<long long>(sizeof(double));
            long long requiredBytes = 0;
            for (int p = 1; p < worldSize; ++p) {
                const long long aBytes = static_cast<long long>(sendCounts[p]) * bytesPerDouble;
                const long long bBytes = static_cast<long long>(matrixElemsInt) * bytesPerDouble;
                requiredBytes += (aBytes + static_cast<long long>(MPI_BSEND_OVERHEAD));
                requiredBytes += (bBytes + static_cast<long long>(MPI_BSEND_OVERHEAD));
            }
            const double safetyFactor = 2.0;
            long double scaled = static_cast<long double>(requiredBytes) * safetyFactor;
            const long long safetyMargin = 4LL * 1024 * 1024;
            long long estimatedBytes = static_cast<long long>(scaled) + safetyMargin;

            if (estimatedBytes > static_cast<long long>(INT_MAX) - 1024) {
                if (worldRank == 0) {
                    std::cerr << "Warning: required MPI_Bsend buffer (" << estimatedBytes << " bytes) exceeds INT_MAX; capping to INT_MAX-1024.\n";
                }
                estimatedBytes = static_cast<long long>(INT_MAX) - 1024;
            }
            if (estimatedBytes < 0)
                estimatedBytes = static_cast<long long>(INT_MAX) - 1024;

            bsendBufferSize = static_cast<int>(estimatedBytes);

            try {
                bsendBuffer = new char[bsendBufferSize];
            }
            catch (const std::bad_alloc& ex) {
                std::cerr << "Error: failed to allocate bsend buffer of size " << bsendBufferSize << " bytes: " << ex.what() << "\n";
                MPI_Abort(MPI_COMM_WORLD, 1);
            }

            const int attachErr = MPI_Buffer_attach(bsendBuffer, bsendBufferSize);
            if (attachErr != MPI_SUCCESS) {
                std::cerr << "Error: MPI_Buffer_attach failed when attaching buffer of size " << bsendBufferSize << " bytes.\n";
                void* detachedPtr = nullptr;
                int detachedSize = 0;
                MPI_Buffer_detach(&detachedPtr, &detachedSize);
                delete[] bsendBuffer;
                bsendBuffer = nullptr;
                MPI_Abort(MPI_COMM_WORLD, 2);
            }
        }

        MPI_Barrier(MPI_COMM_WORLD);

        if (worldRank == 0) {
            for (int p = 0; p < worldSize; ++p) {
                const int count = sendCounts[p];
                const int disp = displacements[p];
                if (p == 0) {
                    if (count > 0) {
                        std::copy(fullA.begin() + disp, fullA.begin() + disp + count, localA.begin());
                    }
                    std::copy(fullB.begin(), fullB.end(), localB.begin());
                    continue;
                }

                const double* sendPtrA = (count > 0) ? (fullA.data() + disp) : nullptr;
                const double* sendPtrB = fullB.data();

                if (sendMode == "manual_std") {
                    if (count > 0)
                        MPI_Send(const_cast<double*>(sendPtrA), count, MPI_DOUBLE, p, 101, MPI_COMM_WORLD);
                    MPI_Send(const_cast<double*>(sendPtrB), matrixElemsInt, MPI_DOUBLE, p, 102, MPI_COMM_WORLD);
                }
                else if (sendMode == "manual_ssend") {
                    if (count > 0)
                        MPI_Ssend(const_cast<double*>(sendPtrA), count, MPI_DOUBLE, p, 101, MPI_COMM_WORLD);
                    MPI_Ssend(const_cast<double*>(sendPtrB), matrixElemsInt, MPI_DOUBLE, p, 102, MPI_COMM_WORLD);
                }
                else if (sendMode == "manual_bsend") {
                    if (count > 0)
                        MPI_Bsend(const_cast<double*>(sendPtrA), count, MPI_DOUBLE, p, 101, MPI_COMM_WORLD);
                    MPI_Bsend(const_cast<double*>(sendPtrB), matrixElemsInt, MPI_DOUBLE, p, 102, MPI_COMM_WORLD);
                }
                else if (sendMode == "manual_rsend") {
                    if (count > 0)
                        MPI_Rsend(const_cast<double*>(sendPtrA), count, MPI_DOUBLE, p, 101, MPI_COMM_WORLD);
                    MPI_Rsend(const_cast<double*>(sendPtrB), matrixElemsInt, MPI_DOUBLE, p, 102, MPI_COMM_WORLD);
                }
                else {
                    if (count > 0)
                        MPI_Send(const_cast<double*>(sendPtrA), count, MPI_DOUBLE, p, 101, MPI_COMM_WORLD);
                    MPI_Send(const_cast<double*>(sendPtrB), matrixElemsInt, MPI_DOUBLE, p, 102, MPI_COMM_WORLD);
                }
            }
        }

        if (worldRank != 0) {
            if (localCount > 0)
                MPI_Wait(&recvRequestA, MPI_STATUS_IGNORE);
            MPI_Wait(&recvRequestB, MPI_STATUS_IGNORE);
        }

        if (sendMode == "manual_bsend" && worldRank == 0) {
            void* detachedPtr = nullptr;
            int detachedSize = 0;
            MPI_Buffer_detach(&detachedPtr, &detachedSize);
            if (bsendBuffer) {
                delete[] bsendBuffer;
                bsendBuffer = nullptr;
            }
        }
    }

    std::vector<double> localC(static_cast<size_t>(localRows) * matrixSize, 0.0);
    for (int ii = 0; ii < localRows; ++ii) {
        const size_t aRowOffset = static_cast<size_t>(ii) * matrixSize;
        const size_t cRowOffset = static_cast<size_t>(ii) * matrixSize;
        for (size_t k = 0; k < matrixSize; ++k) {
            const double aVal = localA[aRowOffset + k];
            const size_t bRowOffset = k * matrixSize;
            for (size_t j = 0; j < matrixSize; ++j) {
                localC[cRowOffset + j] += aVal * localB[bRowOffset + j];
            }
        }
    }

    std::vector<int> recvCounts(worldSize, 0);
    std::vector<int> recvDispls(worldSize, 0);
    if (worldRank == 0) {
        int offsetRows = 0;
        for (int p = 0; p < worldSize; ++p) {
            const int rowsForP = static_cast<int>(baseRows + (p < remainder ? 1u : 0u));
            recvCounts[p] = rowsForP * static_cast<int>(matrixSize);
            recvDispls[p] = offsetRows * static_cast<int>(matrixSize);
            offsetRows += rowsForP;
        }
    }

    std::vector<double> fullC;
    if (worldRank == 0)
        fullC.assign(matrixSize * matrixSize, 0.0);

    MPI_Gatherv(
        (localC.empty() ? nullptr : localC.data()),
        static_cast<int>(localC.size()),
        MPI_DOUBLE,
        (worldRank == 0 ? fullC.data() : nullptr),
        (worldRank == 0 ? recvCounts.data() : nullptr),
        (worldRank == 0 ? recvDispls.data() : nullptr),
        MPI_DOUBLE,
        0,
        MPI_COMM_WORLD
    );

    MPI_Barrier(MPI_COMM_WORLD);
    const double timeEnd = MPI_Wtime();
    const double elapsedSeconds = timeEnd - timeStart;

    if (worldRank == 0) {
        double checksum = 0.0;
        for (double v : fullC) {
            checksum += v;
        }
        std::cout << matrixSize << "," << worldSize << "," << sendMode << "," << std::fixed << std::setprecision(6) << elapsedSeconds << "," << std::setprecision(12) << checksum << std::endl;
    }

    MPI_Finalize();
    return 0;
}
```

---

# 7
```cpp
#include <mpi.h>
#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <cmath>
#include <random>
#include <iomanip>
#include <algorithm>
#include <cstdint>

// Usage:
//   MPI_7 <messageSizeBytes> <numIterations> <computeUnits> <mode> [seed]
// Modes:
//   blocking     - blocking send/recv (MPI_Sendrecv) with computation either before or after
//   nonblocking  - MPI_Irecv/MPI_Isend, do compute, then MPI_Waitall
//   comm_only    - only communication (blocking)
//   compute_only - only computation
//
// Example:
//   mpiexec -n 6 ./MPI_7 65536 50 200 nonblocking 12345

using std::size_t;

static void doComputeWork(int computeUnits) {
    double accumulator = 0.0;
    const int innerLoopCount = 1000;
    for (int u = 0; u < computeUnits; ++u) {
        for (int k = 0; k < innerLoopCount; ++k) {
            double x = static_cast<double>(u * innerLoopCount + k) * 1e-6;
            accumulator += std::sin(x) * std::cos(x + 0.123) + std::sqrt(std::fmod(x + 1.234, 100.0));
        }
    }
    volatile double blackhole = accumulator;
    (void)blackhole;
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int worldSize = 1, worldRank = 0;
    MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    MPI_Comm_rank(MPI_COMM_WORLD, &worldRank);

    if (argc < 5) {
        if (worldRank == 0) {
            std::cerr << "Usage: " << argv[0] << " <messageSizeBytes> <numIterations> <computeUnits> <mode> [seed]\n";
            std::cerr << "mode: blocking | nonblocking | comm_only | compute_only\n";
        }
        MPI_Finalize();
        return 1;
    }

    const long long messageSizeSigned = std::stoll(argv[1]);
    const std::size_t messageSize = static_cast<std::size_t>(std::max<long long>(0LL, messageSizeSigned));
    const int numIterations = std::stoi(argv[2]);
    const int computeUnits = std::stoi(argv[3]);
    const std::string mode = argv[4];
    const unsigned int seed = (argc >= 6) ? static_cast<unsigned int>(std::stoul(argv[5])) : 123456u;

    if (numIterations <= 0 || computeUnits < 0) {
        if (worldRank == 0)
            std::cerr << "Invalid numeric arguments\n";
        MPI_Finalize();
        return 2;
    }

    std::vector<char> sendBuffer(messageSize, 0);
    std::vector<char> recvBuffer(messageSize, 0);

    const int bufferCountInt = (messageSize > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        ? std::numeric_limits<int>::max()
        : static_cast<int>(messageSize);

    std::mt19937_64 rng(static_cast<unsigned long long>(seed + static_cast<unsigned int>(worldRank) * 13u));
    std::uniform_int_distribution<int> dist(0, 255);
    for (size_t i = 0; i < sendBuffer.size(); ++i) {
        sendBuffer[i] = static_cast<char>(dist(rng));
    }

    const int destRank = (worldRank + 1) % worldSize;
    const int srcRank = (worldRank - 1 + worldSize) % worldSize;
    const int tagA = 100;

    // Warm-up
    MPI_Barrier(MPI_COMM_WORLD);
    for (int w = 0; w < 2; ++w) {
        if (mode != "compute_only" && worldSize > 1) {
            MPI_Sendrecv(sendBuffer.data(), bufferCountInt, MPI_BYTE, destRank, tagA,
                recvBuffer.data(), bufferCountInt, MPI_BYTE, srcRank, tagA,
                MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
    }
    MPI_Barrier(MPI_COMM_WORLD);

    double totalWallTime = 0.0;
    double totalCommTime = 0.0;    // measured communication time (blocking sendrecv or Wait)
    double totalComputeTime = 0.0; // measured compute time

    const double globalStart = MPI_Wtime();

    if (mode == "blocking") {
        for (int iter = 0; iter < numIterations; ++iter) {
            const double compStart = MPI_Wtime();
            if (computeUnits > 0)
                doComputeWork(computeUnits);
            const double compEnd = MPI_Wtime();
            totalComputeTime += (compEnd - compStart);

            const double commStart = MPI_Wtime();
            if (worldSize > 1)
                MPI_Sendrecv(sendBuffer.data(), bufferCountInt, MPI_BYTE, destRank, tagA,
                    recvBuffer.data(), bufferCountInt, MPI_BYTE, srcRank, tagA,
                    MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            const double commEnd = MPI_Wtime();
            totalCommTime += (commEnd - commStart);
        }
    }
    else if (mode == "nonblocking") {
        for (int iter = 0; iter < numIterations; ++iter) {
            MPI_Request reqs[2] = {MPI_REQUEST_NULL, MPI_REQUEST_NULL};
            MPI_Status stats[2];

            if (worldSize > 1) {
                MPI_Irecv(recvBuffer.data(), bufferCountInt, MPI_BYTE, srcRank, tagA, MPI_COMM_WORLD, &reqs[0]);
                MPI_Isend(sendBuffer.data(), bufferCountInt, MPI_BYTE, destRank, tagA, MPI_COMM_WORLD, &reqs[1]);
            }

            const double compStart = MPI_Wtime();
            if (computeUnits > 0)
                doComputeWork(computeUnits);
            const double compEnd = MPI_Wtime();
            totalComputeTime += (compEnd - compStart);

            if (worldSize > 1) {
                const double waitStart = MPI_Wtime();
                MPI_Waitall(2, reqs, stats);
                const double waitEnd = MPI_Wtime();
                totalCommTime += (waitEnd - waitStart);
            }
        }
    }
    else if (mode == "comm_only") {
        for (int iter = 0; iter < numIterations; ++iter) {
            const double commStart = MPI_Wtime();
            if (worldSize > 1)
                MPI_Sendrecv(sendBuffer.data(), bufferCountInt, MPI_BYTE, destRank, tagA,
                    recvBuffer.data(), bufferCountInt, MPI_BYTE, srcRank, tagA,
                    MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            const double commEnd = MPI_Wtime();
            totalCommTime += (commEnd - commStart);
        }
    }
    else if (mode == "compute_only") {
        for (int iter = 0; iter < numIterations; ++iter) {
            const double compStart = MPI_Wtime();
            if (computeUnits > 0)
                doComputeWork(computeUnits);
            const double compEnd = MPI_Wtime();
            totalComputeTime += (compEnd - compStart);
        }
    }
    else {
        if (worldRank == 0)
            std::cerr << "Unknown mode: " << mode << "\n";
        MPI_Finalize();
        return 3;
    }

    const double globalEnd = MPI_Wtime();
    totalWallTime = globalEnd - globalStart;

    double sumWallTime = 0.0, sumCommTime = 0.0, sumComputeTime = 0.0;
    MPI_Reduce(&totalWallTime, &sumWallTime, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    MPI_Reduce(&totalCommTime, &sumCommTime, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    MPI_Reduce(&totalComputeTime, &sumComputeTime, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    if (worldRank == 0) {
        const double avgWall = sumWallTime / static_cast<double>(worldSize);
        const double avgComm = sumCommTime / static_cast<double>(worldSize);
        const double avgCompute = sumComputeTime / static_cast<double>(worldSize);

        std::cout << "MPI_7," << static_cast<unsigned long long>(messageSize) << "," << worldSize << "," << mode << "," << numIterations << "," << computeUnits << ","
            << std::fixed << std::setprecision(6) << avgWall << "," << avgComm << "," << avgCompute << std::endl;
    }

    MPI_Finalize();
    return 0;
}
```

---

# 8
```cpp
#include <mpi.h>
#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <cstdlib>
#include <algorithm>
#include <cstdint>

// Usage:
//   MPI_8 <messageSizeBytes> <mode> [numIterations]
//   modes: separate | sendrecv | isend_irecv
// Example:
//   mpiexec -n 2 ./MPI_8 65536 sendrecv 10000

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int worldSize = 1;
    int worldRank = 0;
    MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    MPI_Comm_rank(MPI_COMM_WORLD, &worldRank);

    if (argc < 3) {
        if (worldRank == 0) {
            std::cerr << "Usage: " << argv[0] << " <messageSizeBytes> <mode> [numIterations]\n";
            std::cerr << "mode: separate | sendrecv | isend_irecv\n";
        }
        MPI_Finalize();
        return 1;
    }

    const long long messageSizeSigned = std::stoll(argv[1]);
    const std::size_t messageSize = static_cast<std::size_t>(std::max<long long>(0LL, messageSizeSigned));
    const std::string mode = argv[2];

    int numIterations = 1000;
    if (argc >= 4) {
        numIterations = std::max(1, std::atoi(argv[3]));
    }
    else {
        if (messageSize <= 64) numIterations = 20000;
        else if (messageSize <= 1024) numIterations = 5000;
        else if (messageSize <= 65536) numIterations = 2000;
        else if (messageSize <= 524288) numIterations = 500;
        else if (messageSize <= 2097152) numIterations = 200;
        else numIterations = 50;
    }

    if (worldSize != 2) {
        if (worldRank == 0) {
            std::cerr << "MPI_8 requires exactly 2 MPI processes. Current worldSize=" << worldSize << std::endl;
        }
        MPI_Finalize();
        return 2;
    }

    const int messageSizeInt = (messageSize > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        ? std::numeric_limits<int>::max()
        : static_cast<int>(messageSize);

    std::vector<char> sendBuffer(messageSize, 'x');
    std::vector<char> recvBuffer(messageSize, 0);

    const int tagSend = 100;
    const int tagRecv = tagSend;
    const int partnerRank = (worldRank == 0) ? 1 : 0;

    // Warm-up
    const int warmUpIterations = std::min(10, numIterations);
    MPI_Barrier(MPI_COMM_WORLD);
    for (int i = 0; i < warmUpIterations; ++i) {
        if (mode == "sendrecv") {
            MPI_Sendrecv(sendBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagSend,
                recvBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagRecv,
                MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
        else if (mode == "isend_irecv") {
            MPI_Request reqs[2];
            MPI_Irecv(recvBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagRecv, MPI_COMM_WORLD, &reqs[0]);
            MPI_Isend(sendBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagSend, MPI_COMM_WORLD, &reqs[1]);
            MPI_Waitall(2, reqs, MPI_STATUSES_IGNORE);
        }
        else { // separate
            if (worldRank == 0) {
                MPI_Send(sendBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagSend, MPI_COMM_WORLD);
                MPI_Recv(recvBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagRecv, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            }
            else {
                MPI_Recv(recvBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagSend, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                MPI_Send(sendBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagRecv, MPI_COMM_WORLD);
            }
        }
    }
    MPI_Barrier(MPI_COMM_WORLD);

    const double timeStart = MPI_Wtime();

    if (mode == "sendrecv") {
        for (int iter = 0; iter < numIterations; ++iter) {
            MPI_Sendrecv(sendBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagSend,
                recvBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagRecv,
                MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
    }
    else if (mode == "isend_irecv") {
        for (int iter = 0; iter < numIterations; ++iter) {
            MPI_Request reqs[2];
            MPI_Irecv(recvBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagRecv, MPI_COMM_WORLD, &reqs[0]);
            MPI_Isend(sendBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagSend, MPI_COMM_WORLD, &reqs[1]);
            MPI_Waitall(2, reqs, MPI_STATUSES_IGNORE);
        }
    }
    else { // separate
        for (int iter = 0; iter < numIterations; ++iter) {
            if (worldRank == 0) {
                MPI_Send(sendBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagSend, MPI_COMM_WORLD);
                MPI_Recv(recvBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagRecv, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            }
            else {
                MPI_Recv(recvBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagSend, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                MPI_Send(sendBuffer.data(), messageSizeInt, MPI_CHAR, partnerRank, tagRecv, MPI_COMM_WORLD);
            }
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    const double timeEnd = MPI_Wtime();

    const double totalTimeSeconds = timeEnd - timeStart;
    const double avgRoundTripSeconds = totalTimeSeconds / static_cast<double>(numIterations);

    double bandwidthBytesPerSec = 0.0;
    if (avgRoundTripSeconds > 0.0 && messageSize > 0) {
        bandwidthBytesPerSec = static_cast<double>(messageSize) / (avgRoundTripSeconds * 0.5);
    }

    if (worldRank == 0) {
        std::cout << "MPI_8," << static_cast<unsigned long long>(messageSize) << "," << worldSize << "," << mode << "," << numIterations << ","
            << std::fixed << std::setprecision(6) << totalTimeSeconds << ","
            << std::fixed << std::setprecision(9) << avgRoundTripSeconds << ","
            << std::fixed << std::setprecision(3) << bandwidthBytesPerSec << std::endl;
    }

    MPI_Finalize();
    return 0;
}
```

---

# 9
```cpp
#include <mpi.h>
#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <random>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <algorithm>

// Implemented collectives (custom):
//   customBroadcast (binomial tree)
//   customReduce (binomial tree, sum)
//   customScatter (root sends chunks to targets via pairwise sends)
//   customGather (reverse of scatter)
//   customAllGather (recursive doubling-like)
//   customAllToAll (pairwise cyclic exchanges)
//
// Usage:
//   MPI_9 <opName> <messageSizeBytes> [numIterations]
// opName: bcast | reduce | scatter | gather | allgather | alltoall
// Example:
//   mpiexec -n 4 ./MPI_9 bcast 65536 200

using std::size_t;

constexpr int TAG_BCAST = 1001;
constexpr int TAG_REDUCE = 1002;
constexpr int TAG_SCATTER = 1003;
constexpr int TAG_GATHER = 1004;
constexpr int TAG_ALLGATH = 1005;
constexpr int TAG_ALLTOALL = 1006;

static unsigned long long computeChecksum(const char* data, size_t length) {
    unsigned long long sum = 0ULL;
    for (size_t i = 0; i < length; ++i) {
        sum += static_cast<unsigned char>(data[i]);
    }
    return sum;
}

static void customBroadcast(char* buffer, int countBytes, int root, MPI_Comm comm) {
    int worldSize = 0, worldRank = 0;
    MPI_Comm_size(comm, &worldSize);
    MPI_Comm_rank(comm, &worldRank);

    int rankRel = (worldRank - root + worldSize) % worldSize;

    for (int k = 0; (1 << k) < worldSize; ++k) {
        int mask = (1 << k);
        if (rankRel & mask) {
            int srcRel = rankRel - mask;
            int src = (srcRel + root) % worldSize;
            MPI_Recv(buffer, countBytes, MPI_BYTE, src, TAG_BCAST, comm, MPI_STATUS_IGNORE);
        }
        else {
            int dstRel = rankRel + mask;
            if (dstRel < worldSize) {
                int dst = (dstRel + root) % worldSize;
                MPI_Send(buffer, countBytes, MPI_BYTE, dst, TAG_BCAST, comm);
            }
        }
    }
}

static void customReduce(const double* sendBuf, double* recvBuf, int countDoubles, int root, MPI_Comm comm) {
    int worldSize = 0, worldRank = 0;
    MPI_Comm_size(comm, &worldSize);
    MPI_Comm_rank(comm, &worldRank);

    std::vector<double> localBuf(static_cast<size_t>(countDoubles));
    if (sendBuf != nullptr) {
        std::memcpy(localBuf.data(), sendBuf, static_cast<size_t>(countDoubles) * sizeof(double));
    }
    else {
        std::fill(localBuf.begin(), localBuf.end(), 0.0);
    }

    int rankRel = (worldRank - root + worldSize) % worldSize;

    for (int k = 0; (1 << k) < worldSize; ++k) {
        int mask = (1 << k);
        if (rankRel & mask) {
            int srcRel = rankRel - mask;
            int src = (srcRel + root) % worldSize;
            std::vector<double> recvTemp(static_cast<size_t>(countDoubles));
            MPI_Recv(recvTemp.data(), countDoubles, MPI_DOUBLE, src, TAG_REDUCE, comm, MPI_STATUS_IGNORE);
            for (int i = 0; i < countDoubles; ++i) {
                localBuf[i] += recvTemp[i];
            }
        }
        else {
            int dstRel = rankRel + mask;
            if (dstRel < worldSize) {
                int dst = (dstRel + root) % worldSize;
                MPI_Send(localBuf.data(), countDoubles, MPI_DOUBLE, dst, TAG_REDUCE, comm);
            }
        }
    }

    if (worldRank == root && recvBuf != nullptr) {
        std::memcpy(recvBuf, localBuf.data(), static_cast<size_t>(countDoubles) * sizeof(double));
    }
}

static void customScatter(const char* sendBuffer, char* recvBuffer, int messageSize, int root, MPI_Comm comm) {
    int worldSize = 0, worldRank = 0;
    MPI_Comm_size(comm, &worldSize);
    MPI_Comm_rank(comm, &worldRank);

    if (worldRank == root) {
        for (int p = 0; p < worldSize; ++p) {
            if (p == root) {
                std::memcpy(recvBuffer, sendBuffer + static_cast<size_t>(p) * static_cast<size_t>(messageSize), static_cast<size_t>(messageSize));
            }
            else {
                MPI_Send(sendBuffer + static_cast<size_t>(p) * static_cast<size_t>(messageSize), messageSize, MPI_BYTE, p, TAG_SCATTER, comm);
            }
        }
    }
    else {
        MPI_Recv(recvBuffer, messageSize, MPI_BYTE, root, TAG_SCATTER, comm, MPI_STATUS_IGNORE);
    }
}

static void customGather(const char* sendBuffer, char* recvBuffer, int messageSize, int root, MPI_Comm comm) {
    int worldSize = 0, worldRank = 0;
    MPI_Comm_size(comm, &worldSize);
    MPI_Comm_rank(comm, &worldRank);

    if (worldRank == root) {
        std::memcpy(recvBuffer + static_cast<size_t>(root) * static_cast<size_t>(messageSize), sendBuffer, static_cast<size_t>(messageSize));
        for (int p = 0; p < worldSize; ++p) {
            if (p == root)
                continue;
            MPI_Recv(recvBuffer + static_cast<size_t>(p) * static_cast<size_t>(messageSize), messageSize, MPI_BYTE, p, TAG_GATHER, comm, MPI_STATUS_IGNORE);
        }
    }
    else {
        MPI_Send(sendBuffer, messageSize, MPI_BYTE, root, TAG_GATHER, comm);
    }
}

static void customAllGather(const char* sendBuffer, char* recvBuffer, int messageSize, MPI_Comm comm) {
    int worldSize = 0, worldRank = 0;
    MPI_Comm_size(comm, &worldSize);
    MPI_Comm_rank(comm, &worldRank);

    std::memcpy(recvBuffer + static_cast<size_t>(worldRank) * static_cast<size_t>(messageSize),
        sendBuffer, static_cast<size_t>(messageSize));

    int maxSteps = 0;
    while ((1 << maxSteps) < worldSize) {
        ++maxSteps;
    }

    for (int k = 0; k < maxSteps; ++k) {
        int partner = worldRank ^ (1 << k);
        if (partner >= worldSize)
            continue;

        size_t knownStart = static_cast<size_t>(worldRank & ~((1 << k) - 1));
        size_t knownCount = static_cast<size_t>(1ULL << k);
        if (knownStart + knownCount > static_cast<size_t>(worldSize)) {
            knownCount = static_cast<size_t>(worldSize) - knownStart;
        }
        size_t sendBytes = knownCount * static_cast<size_t>(messageSize);

        std::vector<char> tempSend;
        tempSend.resize(sendBytes);
        std::memcpy(tempSend.data(), recvBuffer + knownStart * static_cast<size_t>(messageSize), sendBytes);

        int sendCountInt = (sendBytes > static_cast<size_t>(std::numeric_limits<int>::max()))
            ? std::numeric_limits<int>::max()
            : static_cast<int>(sendBytes);

        MPI_Sendrecv_replace(tempSend.data(), sendCountInt, MPI_BYTE, partner, TAG_ALLGATH, partner, TAG_ALLGATH, comm, MPI_STATUS_IGNORE);

        size_t partnerKnownStart = static_cast<size_t>(partner & ~((1 << k) - 1));
        size_t recvBytes = sendBytes;
        if (partnerKnownStart + recvBytes / static_cast<size_t>(messageSize) > static_cast<size_t>(worldSize)) {
            recvBytes = (static_cast<size_t>(worldSize) - partnerKnownStart) * static_cast<size_t>(messageSize);
        }
        std::memcpy(recvBuffer + partnerKnownStart * static_cast<size_t>(messageSize), tempSend.data(), recvBytes);
    }
}

static void customAllToAll(const char* sendBuffer, char* recvBuffer, int chunkSize, MPI_Comm comm) {
    int worldSize = 0, worldRank = 0;
    MPI_Comm_size(comm, &worldSize);
    MPI_Comm_rank(comm, &worldRank);

    std::memcpy(recvBuffer + static_cast<size_t>(worldRank) * static_cast<size_t>(chunkSize),
        sendBuffer + static_cast<size_t>(worldRank) * static_cast<size_t>(chunkSize),
        static_cast<size_t>(chunkSize));

    for (int step = 1; step < worldSize; ++step) {
        int sendTo = (worldRank + step) % worldSize;
        int recvFrom = (worldRank - step + worldSize) % worldSize;
        const char* sendPtr = sendBuffer + static_cast<size_t>(sendTo) * static_cast<size_t>(chunkSize);
        char* recvPtr = recvBuffer + static_cast<size_t>(recvFrom) * static_cast<size_t>(chunkSize);
        MPI_Sendrecv(sendPtr, chunkSize, MPI_BYTE, sendTo, TAG_ALLTOALL,
            recvPtr, chunkSize, MPI_BYTE, recvFrom, TAG_ALLTOALL,
            comm, MPI_STATUS_IGNORE);
    }
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int worldSize = 1, worldRank = 0;
    MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    MPI_Comm_rank(MPI_COMM_WORLD, &worldRank);

    if (argc < 3) {
        if (worldRank == 0) {
            std::cerr << "Usage: " << argv[0] << " <opName> <messageSizeBytes> [numIterations]\n";
            std::cerr << "opName: bcast | reduce | scatter | gather | allgather | alltoall\n";
        }
        MPI_Finalize();
        return 1;
    }

    const std::string opName = argv[1];
    const long long messageSizeBytesLL = std::stoll(argv[2]);
    const long long messageSizeBytesNonNeg = (messageSizeBytesLL < 0) ? 0LL : messageSizeBytesLL;

    if (messageSizeBytesNonNeg > static_cast<long long>(std::numeric_limits<int>::max())) {
        if (worldRank == 0) {
            std::cerr << "Warning: messageSizeBytes exceeds INT_MAX; capping to INT_MAX for MPI calls.\n";
        }
    }
    const int messageSizeBytes = (messageSizeBytesNonNeg > static_cast<long long>(std::numeric_limits<int>::max()))
        ? std::numeric_limits<int>::max()
        : static_cast<int>(messageSizeBytesNonNeg);

    int numIterations = 100;
    if (argc >= 4) numIterations = std::max(1, std::atoi(argv[3]));
    if (argc < 4) {
        if (messageSizeBytes <= 64) numIterations = 20000;
        else if (messageSizeBytes <= 1024) numIterations = 5000;
        else if (messageSizeBytes <= 65536) numIterations = 2000;
        else if (messageSizeBytes <= 524288) numIterations = 500;
        else numIterations = 100;
    }

    const int chunk = messageSizeBytes;

    std::vector<char> sendBuffer;
    std::vector<char> recvBuffer;
    std::vector<double> sendReduceD;
    std::vector<double> recvReduceD;

    if (opName == "bcast") {
        sendBuffer.resize(static_cast<size_t>(messageSizeBytes), 0);
        recvBuffer.resize(static_cast<size_t>(messageSizeBytes), 0);
    }
    else if (opName == "reduce") {
        int countDoubles = std::max(1, messageSizeBytes / static_cast<int>(sizeof(double)));
        sendReduceD.resize(static_cast<size_t>(countDoubles));
        recvReduceD.resize(static_cast<size_t>(countDoubles));
    }
    else if (opName == "scatter" || opName == "gather" || opName == "allgather" || opName == "alltoall") {
        sendBuffer.resize(static_cast<size_t>(chunk) * static_cast<size_t>(worldSize));
        recvBuffer.resize(static_cast<size_t>(chunk) * static_cast<size_t>(worldSize));
    }
    else {
        if (worldRank == 0) std::cerr << "Unknown opName: " << opName << "\n";
        MPI_Finalize();
        return 2;
    }

    unsigned int seed = 123456u + static_cast<unsigned int>(worldRank) * 33u;
    std::mt19937_64 rng(static_cast<unsigned long long>(seed));
    std::uniform_int_distribution<int> dist(0, 255);

    if (!sendBuffer.empty()) {
        for (size_t i = 0; i < sendBuffer.size(); ++i) {
            sendBuffer[i] = static_cast<char>(dist(rng));
        }
    }
    if (!recvBuffer.empty())
        std::fill(recvBuffer.begin(), recvBuffer.end(), 0);
    if (!sendReduceD.empty()) {
        for (size_t i = 0; i < sendReduceD.size(); ++i) {
            sendReduceD[i] = static_cast<double>((rng() % 1000) / 7.0);
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);

    // Warm-up
    if (opName == "bcast") {
        int root = 0;
        if (worldRank == root)
            std::memcpy(recvBuffer.data(), sendBuffer.data(), static_cast<size_t>(messageSizeBytes));
        customBroadcast(recvBuffer.data(), messageSizeBytes, root, MPI_COMM_WORLD);
    }
    else if (opName == "reduce") {
        int root = 0;
        std::vector<double> tmpRecv(sendReduceD.size(), 0.0);
        customReduce(sendReduceD.data(), tmpRecv.data(), static_cast<int>(sendReduceD.size()), root, MPI_COMM_WORLD);
    }
    else if (opName == "scatter") {
        customScatter(sendBuffer.data(), recvBuffer.data(), chunk, 0, MPI_COMM_WORLD);
    }
    else if (opName == "gather") {
        customGather(sendBuffer.data(), recvBuffer.data(), chunk, 0, MPI_COMM_WORLD);
    }
    else if (opName == "allgather") {
        customAllGather(sendBuffer.empty() ? nullptr : sendBuffer.data() + static_cast<size_t>(worldRank) * static_cast<size_t>(chunk),
            recvBuffer.data(), chunk, MPI_COMM_WORLD);
    }
    else if (opName == "alltoall") {
        customAllToAll(sendBuffer.data(), recvBuffer.data(), chunk, MPI_COMM_WORLD);
    }

    MPI_Barrier(MPI_COMM_WORLD);

    // measure custom
    double startCustom = MPI_Wtime();
    for (int it = 0; it < numIterations; ++it) {
        if (opName == "bcast") {
            int root = 0;
            if (worldRank == root)
                std::memcpy(recvBuffer.data(), sendBuffer.data(), static_cast<size_t>(messageSizeBytes));
            customBroadcast(recvBuffer.data(), messageSizeBytes, root, MPI_COMM_WORLD);
        }
        else if (opName == "reduce") {
            int root = 0;
            std::vector<double> tmpRecv(sendReduceD.size(), 0.0);
            customReduce(sendReduceD.data(), tmpRecv.data(), static_cast<int>(sendReduceD.size()), root, MPI_COMM_WORLD);
            if (worldRank == root)
                std::memcpy(recvReduceD.data(), tmpRecv.data(), tmpRecv.size() * sizeof(double));
        }
        else if (opName == "scatter") {
            customScatter(sendBuffer.data(), recvBuffer.data(), chunk, 0, MPI_COMM_WORLD);
        }
        else if (opName == "gather") {
            customGather(sendBuffer.data(), recvBuffer.data(), chunk, 0, MPI_COMM_WORLD);
        }
        else if (opName == "allgather") {
            customAllGather(sendBuffer.data() + static_cast<size_t>(worldRank) * static_cast<size_t>(chunk), recvBuffer.data(), chunk, MPI_COMM_WORLD);
        }
        else if (opName == "alltoall") {
            customAllToAll(sendBuffer.data(), recvBuffer.data(), chunk, MPI_COMM_WORLD);
        }
    }
    MPI_Barrier(MPI_COMM_WORLD);
    double endCustom = MPI_Wtime();
    double customTime = (endCustom - startCustom) / static_cast<double>(numIterations);

    // measure MPI builtin
    MPI_Barrier(MPI_COMM_WORLD);
    double startMpi = MPI_Wtime();
    for (int it = 0; it < numIterations; ++it) {
        if (opName == "bcast") {
            int root = 0;
            if (worldRank == root)
                std::memcpy(recvBuffer.data(), sendBuffer.data(), static_cast<size_t>(messageSizeBytes));
            MPI_Bcast(recvBuffer.data(), messageSizeBytes, MPI_BYTE, root, MPI_COMM_WORLD);
        }
        else if (opName == "reduce") {
            int root = 0;
            std::vector<double> tmpRecv(sendReduceD.size(), 0.0);
            MPI_Reduce(sendReduceD.data(), tmpRecv.data(), static_cast<int>(sendReduceD.size()), MPI_DOUBLE, MPI_SUM, root, MPI_COMM_WORLD);
            if (worldRank == root)
                std::memcpy(recvReduceD.data(), tmpRecv.data(), tmpRecv.size() * sizeof(double));
        }
        else if (opName == "scatter") {
            int root = 0;
            MPI_Scatter((worldRank == root ? sendBuffer.data() : nullptr), chunk, MPI_BYTE,
                recvBuffer.data(), chunk, MPI_BYTE, root, MPI_COMM_WORLD);
        }
        else if (opName == "gather") {
            int root = 0;
            MPI_Gather(sendBuffer.data(), chunk, MPI_BYTE,
                (worldRank == root ? recvBuffer.data() : nullptr), chunk, MPI_BYTE, root, MPI_COMM_WORLD);
        }
        else if (opName == "allgather") {
            MPI_Allgather(sendBuffer.data() + static_cast<size_t>(worldRank) * static_cast<size_t>(chunk), chunk, MPI_BYTE,
                recvBuffer.data(), chunk, MPI_BYTE, MPI_COMM_WORLD);
        }
        else if (opName == "alltoall") {
            MPI_Alltoall(sendBuffer.data(), chunk, MPI_BYTE,
                recvBuffer.data(), chunk, MPI_BYTE, MPI_COMM_WORLD);
        }
    }
    MPI_Barrier(MPI_COMM_WORLD);
    double endMpi = MPI_Wtime();
    double mpiTime = (endMpi - startMpi) / static_cast<double>(numIterations);

    unsigned long long checksum = 0ULL;
    if (opName == "bcast") {
        checksum = computeChecksum(recvBuffer.data(), static_cast<size_t>(messageSizeBytes));
    }
    else if (opName == "reduce") {
        if (worldRank == 0) {
            const char* bytes = reinterpret_cast<const char*>(recvReduceD.data());
            checksum = computeChecksum(bytes, recvReduceD.size() * sizeof(double));
        }
    }
    else if (opName == "scatter") {
        unsigned long long localSum = computeChecksum(recvBuffer.data(), static_cast<size_t>(chunk));
        MPI_Reduce(&localSum, &checksum, 1, MPI_UNSIGNED_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);
    }
    else if (opName == "gather") {
        if (worldRank == 0)
            checksum = computeChecksum(recvBuffer.data(), static_cast<size_t>(chunk) * static_cast<size_t>(worldSize));
    }
    else if (opName == "allgather") {
        unsigned long long localSum = computeChecksum(recvBuffer.data(), static_cast<size_t>(chunk) * static_cast<size_t>(worldSize));
        MPI_Reduce(&localSum, &checksum, 1, MPI_UNSIGNED_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);
    }
    else if (opName == "alltoall") {
        unsigned long long localSum = computeChecksum(recvBuffer.data(), static_cast<size_t>(chunk) * static_cast<size_t>(worldSize));
        MPI_Reduce(&localSum, &checksum, 1, MPI_UNSIGNED_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);
    }

    if (worldRank == 0) {
        std::cout << "MPI_9," << opName << "," << messageSizeBytes << "," << worldSize << ","
            << std::fixed << std::setprecision(9) << customTime << ","
            << std::fixed << std::setprecision(9) << mpiTime << "," << checksum << std::endl;
    }

    MPI_Finalize();
    return 0;
}
```

---

# 10
```cpp
#include <mpi.h>
#include <iostream>
#include <vector>
#include <random>
#include <string>
#include <cstring>
#include <chrono>
#include <iomanip>
#include <cstddef>
#include <cstdint>
#include <algorithm>

// Usage:
//   MPI_10 <matrixRows> <matrixCols> <blockRows> <blockCols> <method> [seed]
// method: derived | pack | manual

using std::size_t;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int worldSize = 1, worldRank = 0;
    MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    MPI_Comm_rank(MPI_COMM_WORLD, &worldRank);

    if (argc < 6) {
        if (worldRank == 0) {
            std::cerr << "Usage: " << argv[0] << " <matrixRows> <matrixCols> <blockRows> <blockCols> <method> [seed]\n";
            std::cerr << "method: derived | pack | manual\n";
        }
        MPI_Finalize();
        return 1;
    }

    const long long matrixRowsLL = std::stoll(argv[1]);
    const long long matrixColsLL = std::stoll(argv[2]);
    const long long blockRowsLL = std::stoll(argv[3]);
    const long long blockColsLL = std::stoll(argv[4]);
    const std::string method = argv[5];
    const unsigned int seed = (argc >= 7) ? static_cast<unsigned int>(std::stoul(argv[6])) : 123456u;

    if (matrixRowsLL <= 0 || matrixColsLL <= 0 || blockRowsLL <= 0 || blockColsLL <= 0) {
        if (worldRank == 0) std::cerr << "All sizes must be > 0\n";
        MPI_Finalize();
        return 2;
    }

    const size_t matrixRows = static_cast<size_t>(matrixRowsLL);
    const size_t matrixCols = static_cast<size_t>(matrixColsLL);
    const size_t blockRows = static_cast<size_t>(blockRowsLL);
    const size_t blockCols = static_cast<size_t>(blockColsLL);

    if (blockRows > matrixRows || blockCols > matrixCols) {
        if (worldRank == 0) std::cerr << "blockRows/blockCols must be <= matrixRows/matrixCols\n";
        MPI_Finalize();
        return 3;
    }

    std::vector<double> fullMatrix;
    if (worldRank == 0) {
        fullMatrix.assign(matrixRows * matrixCols, 0.0);
        std::mt19937_64 generator(static_cast<unsigned long long>(seed));
        std::uniform_real_distribution<double> distribution(0.0, 1.0);
        for (size_t i = 0; i < matrixRows; ++i) {
            const size_t rowOff = i * matrixCols;
            for (size_t j = 0; j < matrixCols; ++j) {
                fullMatrix[rowOff + j] = distribution(generator);
            }
        }
    }

    const size_t blockSizeElements = blockRows * blockCols;
    std::vector<double> recvBuffer(blockSizeElements, 0.0);

    auto computeStart = [&](int targetRank) -> std::pair<int, int> {
        size_t startRow = (static_cast<size_t>(targetRank) * blockRows) % matrixRows;
        size_t startCol = (static_cast<size_t>(targetRank) * blockCols) % matrixCols;
        if (startRow + blockRows > matrixRows)
            startRow = matrixRows - blockRows;
        if (startCol + blockCols > matrixCols)
            startCol = matrixCols - blockCols;
        return {static_cast<int>(startRow), static_cast<int>(startCol)};
        };

    MPI_Barrier(MPI_COMM_WORLD);
    double timeStart = MPI_Wtime();

    if (method == "derived") {
        MPI_Datatype vectorType;
        MPI_Type_vector(static_cast<int>(blockRows), static_cast<int>(blockCols), static_cast<int>(matrixCols), MPI_DOUBLE, &vectorType);

        MPI_Datatype resizedType;
        MPI_Aint lb = 0;
        MPI_Aint extent = static_cast<MPI_Aint>(sizeof(double) * blockCols);
        MPI_Type_create_resized(vectorType, lb, extent, &resizedType);
        MPI_Type_commit(&resizedType);

        if (worldRank == 0) {
            for (int p = 1; p < worldSize; ++p) {
                auto [startRow, startCol] = computeStart(p);
                double* sendPtr = fullMatrix.data() + static_cast<size_t>(startRow) * matrixCols + static_cast<size_t>(startCol);
                MPI_Send(sendPtr, 1, resizedType, p, 100 + p, MPI_COMM_WORLD);
            }
        }
        else {
            MPI_Recv(recvBuffer.data(), static_cast<int>(blockSizeElements), MPI_DOUBLE, 0, 100 + worldRank, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }

        MPI_Type_free(&resizedType);
        MPI_Type_free(&vectorType);
    }
    else if (method == "pack") {
        int packRowSize = 0;
        MPI_Pack_size(static_cast<int>(blockCols), MPI_DOUBLE, MPI_COMM_WORLD, &packRowSize);
        int packBufferSize = packRowSize * static_cast<int>(blockRows) + 1024;
        if (packBufferSize < 0)
            packBufferSize = 1024;
        std::vector<char> packBuffer(static_cast<size_t>(packBufferSize));

        if (worldRank == 0) {
            for (int p = 1; p < worldSize; ++p) {
                auto [startRow, startCol] = computeStart(p);
                int position = 0;
                for (int r = 0; r < static_cast<int>(blockRows); ++r) {
                    double* srcPtr = fullMatrix.data() + static_cast<size_t>(startRow + r) * matrixCols + static_cast<size_t>(startCol);
                    MPI_Pack(srcPtr, static_cast<int>(blockCols), MPI_DOUBLE, packBuffer.data(), packBufferSize, &position, MPI_COMM_WORLD);
                }
                MPI_Send(packBuffer.data(), position, MPI_PACKED, p, 200 + p, MPI_COMM_WORLD);
            }
        }
        else {
            MPI_Status status;
            MPI_Probe(0, 200 + worldRank, MPI_COMM_WORLD, &status);
            int incomingSize = 0;
            MPI_Get_count(&status, MPI_PACKED, &incomingSize);
            std::vector<char> incomingBuffer(static_cast<size_t>(incomingSize));
            MPI_Recv(incomingBuffer.data(), incomingSize, MPI_PACKED, 0, 200 + worldRank, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

            int position = 0;
            for (int r = 0; r < static_cast<int>(blockRows); ++r) {
                MPI_Unpack(incomingBuffer.data(), incomingSize, &position,
                    recvBuffer.data() + static_cast<size_t>(r) * blockCols, static_cast<int>(blockCols), MPI_DOUBLE, MPI_COMM_WORLD);
            }
        }
    }
    else if (method == "manual") {
        std::vector<double> packBuffer(blockSizeElements);
        if (worldRank == 0) {
            for (int p = 1; p < worldSize; ++p) {
                auto [startRow, startCol] = computeStart(p);
                double* dstPtr = packBuffer.data();
                for (int r = 0; r < static_cast<int>(blockRows); ++r) {
                    double* srcPtr = fullMatrix.data() + static_cast<size_t>(startRow + r) * matrixCols + static_cast<size_t>(startCol);
                    std::memcpy(dstPtr + static_cast<size_t>(r) * blockCols, srcPtr, static_cast<size_t>(blockCols) * sizeof(double));
                }
                MPI_Send(packBuffer.data(), static_cast<int>(blockSizeElements), MPI_DOUBLE, p, 300 + p, MPI_COMM_WORLD);
            }
        }
        else {
            MPI_Recv(recvBuffer.data(), static_cast<int>(blockSizeElements), MPI_DOUBLE, 0, 300 + worldRank, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
    }
    else {
        if (worldRank == 0)
            std::cerr << "Unknown method: " << method << "\n";
        MPI_Finalize();
        return 4;
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double timeEnd = MPI_Wtime();
    double elapsedSeconds = timeEnd - timeStart;

    double localSum = 0.0;
    if (worldRank != 0) {
        for (size_t i = 0; i < blockSizeElements; ++i) {
            localSum += recvBuffer[i];
        }
    }
    double globalSum = 0.0;
    MPI_Reduce(&localSum, &globalSum, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    if (worldRank == 0) {
        std::cout << "MPI_9," << method << "," << matrixRows << "," << matrixCols << "," << blockRows << "," << blockCols << "," << worldSize << ","
            << std::fixed << std::setprecision(6) << elapsedSeconds << "," << std::setprecision(12) << globalSum << std::endl;
    }

    MPI_Finalize();
    return 0;
}
```

---

# 11
```cpp
#include <mpi.h>
#include <iostream>
#include <vector>
#include <algorithm>
#include <string>
#include <cmath>
#include <numeric>
#include <iomanip>

// Usage:
//   MPI_11 <numIterations> [gridRows gridCols] [seed]

static double computeMedian(std::vector<double>& valuesVector) {
    if (valuesVector.empty())
        return 0.0;
    std::sort(valuesVector.begin(), valuesVector.end());
    const std::size_t n = valuesVector.size();

    if (n % 2 == 1)
        return valuesVector[n / 2];
    return 0.5 * (valuesVector[n / 2 - 1] + valuesVector[n / 2]);
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int worldSize = 1;
    int worldRank = 0;
    MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    MPI_Comm_rank(MPI_COMM_WORLD, &worldRank);

    std::size_t numIterations = 1000u;
    if (argc >= 2) {
        numIterations = static_cast<std::size_t>(std::max(1, std::atoi(argv[1])));
    }

    int gridRows = 0;
    int gridCols = 0;
    if (argc >= 4) {
        gridRows = std::max(1, std::atoi(argv[2]));
        gridCols = std::max(1, std::atoi(argv[3]));
    }
    else {
        int approx = static_cast<int>(std::floor(std::sqrt(static_cast<double>(worldSize))));
        int selectedRows = 1;
        for (int r = approx; r >= 1; --r) {
            if (worldSize % r == 0) {
                selectedRows = r;
                break;
            }
        }
        gridRows = selectedRows;
        gridCols = worldSize / gridRows;
    }

    if (gridRows * gridCols != worldSize) {
        if (worldRank == 0) {
            std::cerr << "Grid size mismatch: gridRows * gridCols != numProcesses\n";
            std::cerr << "Requested: " << gridRows << " x " << gridCols << " , but numProcesses = " << worldSize << "\n";
        }
        MPI_Finalize();
        return 2;
    }

    int dims[2] = { gridRows, gridCols };
    int periods[2] = { 0, 0 };
    MPI_Comm cartComm = MPI_COMM_NULL;
    MPI_Cart_create(MPI_COMM_WORLD, 2, dims, periods, 1, &cartComm);

    int coords[2] = { 0, 0 };
    MPI_Cart_coords(cartComm, worldRank, 2, coords);
    int myRow = coords[0];
    int myCol = coords[1];

    int remainDimsRow[2] = { 0, 1 };
    MPI_Comm rowComm = MPI_COMM_NULL;

    int err = MPI_SUCCESS;
    err = MPI_Cart_sub(cartComm, remainDimsRow, &rowComm);
    if (err != MPI_SUCCESS || cartComm == MPI_COMM_NULL) {
        char errString[MPI_MAX_ERROR_STRING];
        int errLen = 0;
        MPI_Error_string(err, errString, &errLen);
        if (worldRank == 0) std::cerr << "MPI_Cart_create failed: err=" << err << " msg=" << std::string(errString, errLen) << std::endl;
    }
    else {
        if (worldRank == 0) std::cerr << "MPI_Cart_create OK" << std::endl;
    }

    int remainDimsCol[2] = { 1, 0 };
    MPI_Comm colComm = MPI_COMM_NULL;
    MPI_Cart_sub(cartComm, remainDimsCol, &colComm);

    std::vector<std::pair<std::string, MPI_Comm>> commList;
    commList.emplace_back(std::string("world"), MPI_COMM_WORLD);
    commList.emplace_back(std::string("row"), rowComm);
    commList.emplace_back(std::string("col"), colComm);

    const double localValueBase = static_cast<double>(worldRank + 1);

    for (const auto& commEntry : commList) {
        const std::string commLabel = commEntry.first;
        MPI_Comm measuredComm = commEntry.second;

        std::vector<double> iterationTimes;
        iterationTimes.reserve(numIterations);

        for (std::size_t iter = 0; iter < numIterations; ++iter) {
            const double localValue = localValueBase + 1e-6 * static_cast<double>(iter);

            MPI_Barrier(measuredComm);

            const double t0 = MPI_Wtime();
            double globalSum = 0.0;
            MPI_Allreduce(&localValue, &globalSum, 1, MPI_DOUBLE, MPI_SUM, measuredComm);
            const double t1 = MPI_Wtime();
            iterationTimes.push_back(t1 - t0);
        }

        const double medianTime = computeMedian(iterationTimes);

        const double localValueCheck = localValueBase;
        double globalSumCheck = 0.0;
        MPI_Allreduce(&localValueCheck, &globalSumCheck, 1, MPI_DOUBLE, MPI_SUM, measuredComm);

        if (worldRank == 0) {
            std::cout << "MPI_11,"
                << gridRows << "," << gridCols << ","
                << worldSize << ","
                << commLabel << ","
                << std::fixed << std::setprecision(6) << medianTime << ","
                << std::setprecision(12) << globalSumCheck << std::endl;
        }
    }

    if (rowComm != MPI_COMM_NULL)
        MPI_Comm_free(&rowComm);
    if (colComm != MPI_COMM_NULL)
        MPI_Comm_free(&colComm);
    if (cartComm != MPI_COMM_NULL)
        MPI_Comm_free(&cartComm);

    MPI_Finalize();
    return 0;
}
```

---

# 12
```cpp
#include <mpi.h>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <iomanip>

// Usage:
//   MPI_12 <numIterations> [gridRows gridCols]

static double computeAverage(double value) {
    return value;
}

static void printLineOnRoot(int worldRank, const std::string& line) {
    if (worldRank == 0) std::cout << line << std::endl;
}

static std::pair<int, int> chooseGridDims(int worldSize, int requestedRows, int requestedCols) {
    if (requestedRows > 0 && requestedCols > 0) {
        if (requestedRows * requestedCols == worldSize)
            return { requestedRows, requestedCols };
    }
    int approx = static_cast<int>(std::floor(std::sqrt(static_cast<double>(worldSize))));
    for (int r = approx; r >= 1; --r) {
        if (worldSize % r == 0) {
            return { r, worldSize / r };
        }
    }
    return { 1, worldSize };
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int worldSize = 1;
    int worldRank = 0;
    MPI_Comm_size(MPI_COMM_WORLD, &worldSize);
    MPI_Comm_rank(MPI_COMM_WORLD, &worldRank);

    int numIterations = 200;
    int requestedRows = 0, requestedCols = 0;
    if (argc >= 2) numIterations = std::max(1, std::atoi(argv[1]));
    if (argc >= 4) {
        requestedRows = std::max(1, std::atoi(argv[2]));
        requestedCols = std::max(1, std::atoi(argv[3]));
    }

    auto gridDims = chooseGridDims(worldSize, requestedRows, requestedCols);
    int gridRows = gridDims.first;
    int gridCols = gridDims.second;

    // 1) Cartesian (non-periodic)
    // 2) Torus (periodic both dims)
    // 3) Graph (custom adjacency)
    // 4) Star (center connected to all)

    auto measureAllreduceAvg = [&](MPI_Comm comm, int iterations, double& outFinalGlobal) -> double {
        if (comm == MPI_COMM_NULL) {
            outFinalGlobal = 0.0;
            return -1.0;
        }
        double localValue = static_cast<double>(worldRank + 1);

        MPI_Barrier(comm);
        double t0 = MPI_Wtime();
        double globalValue = 0.0;
        for (int it = 0; it < iterations; ++it) {
            double iterValue = localValue + 1e-7 * it;
            MPI_Allreduce(&iterValue, &globalValue, 1, MPI_DOUBLE, MPI_SUM, comm);
        }
        double t1 = MPI_Wtime();
        double localElapsed = t1 - t0;
        double maxElapsed = 0.0;
        MPI_Reduce(&localElapsed, &maxElapsed, 1, MPI_DOUBLE, MPI_MAX, 0, comm);
        double reducedFinal = globalValue;
        double finalGlobalOnWorldRoot = 0.0;
        MPI_Reduce(&reducedFinal, &finalGlobalOnWorldRoot, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
        outFinalGlobal = finalGlobalOnWorldRoot;
        if (maxElapsed <= 0.0)
            return 0.0;
        return maxElapsed / static_cast<double>(iterations);
        };

    // --- 1) Cartesian ---
    MPI_Comm cartComm = MPI_COMM_NULL;
    {
        int dims[2] = { gridRows, gridCols };
        int periods[2] = { 0, 0 };
        int reorder = 1;
        MPI_Cart_create(MPI_COMM_WORLD, 2, dims, periods, reorder, &cartComm);
    }

    if (cartComm != MPI_COMM_NULL) {
        int cartRank = -1;
        MPI_Comm_rank(cartComm, &cartRank);
        int coords[2] = { 0, 0 };
        MPI_Cart_coords(cartComm, cartRank, 2, coords);
        int left = MPI_PROC_NULL, right = MPI_PROC_NULL, up = MPI_PROC_NULL, down = MPI_PROC_NULL;
        MPI_Cart_shift(cartComm, 1, 1, &left, &right);
        MPI_Cart_shift(cartComm, 0, 1, &up, &down);
        std::cout << "CART,worldRank=" << worldRank << ",cartRank=" << cartRank
            << ",coords=" << coords[0] << "x" << coords[1]
            << ",neighbors(left,right,up,down)=" << left << "," << right << "," << up << "," << down << std::endl;
    }
    else {
        if (worldRank == 0)
            std::cout << "CART,creation_failed" << std::endl;
    }

    double finalGlobal = 0.0;
    double avgTimeCart = -1.0;
    if (cartComm != MPI_COMM_NULL) {
        avgTimeCart = measureAllreduceAvg(cartComm, numIterations, finalGlobal);
    }

    if (worldRank == 0) {
        std::ostringstream oss;
        oss << "MPI_12,cart," << gridRows << "," << gridCols << "," << worldSize << ","
            << (cartComm != MPI_COMM_NULL ? "1" : "0") << ","
            << std::fixed << std::setprecision(6) << avgTimeCart << "," << std::setprecision(12) << finalGlobal;
        std::cout << oss.str() << std::endl;
    }

    // --- 2) Torus (periodic Cartesian) ---
    MPI_Comm torusComm = MPI_COMM_NULL;
    {
        int dims[2] = { gridRows, gridCols };
        int periods[2] = { 1, 1 };
        int reorder = 1;
        MPI_Cart_create(MPI_COMM_WORLD, 2, dims, periods, reorder, &torusComm);
    }

    if (torusComm != MPI_COMM_NULL) {
        int torusRank; MPI_Comm_rank(torusComm, &torusRank);
        int coords[2]; MPI_Cart_coords(torusComm, torusRank, 2, coords);
        int left = MPI_PROC_NULL, right = MPI_PROC_NULL, up = MPI_PROC_NULL, down = MPI_PROC_NULL;
        MPI_Cart_shift(torusComm, 1, 1, &left, &right);
        MPI_Cart_shift(torusComm, 0, 1, &up, &down);
        std::cout << "TORUS,worldRank=" << worldRank << ",torusRank=" << torusRank
            << ",coords=" << coords[0] << "x" << coords[1]
            << ",neighbors(left,right,up,down)=" << left << "," << right << "," << up << "," << down << std::endl;
    }
    else {
        if (worldRank == 0)
            std::cout << "TORUS,creation_failed" << std::endl;
    }

    double avgTimeTorus = -1.0;
    finalGlobal = 0.0;
    if (torusComm != MPI_COMM_NULL) {
        avgTimeTorus = measureAllreduceAvg(torusComm, numIterations, finalGlobal);
    }
    if (worldRank == 0) {
        std::ostringstream oss;
        oss << "MPI_12,torus," << gridRows << "," << gridCols << "," << worldSize << ","
            << (torusComm != MPI_COMM_NULL ? "1" : "0") << ","
            << std::fixed << std::setprecision(6) << avgTimeTorus << "," << std::setprecision(12) << finalGlobal;
        std::cout << oss.str() << std::endl;
    }

    // --- 3) Graph topology (custom adjacency) ---
    MPI_Comm graphComm = MPI_COMM_NULL;
    std::vector<int> index;
    std::vector<int> edges;
    {
        index.resize(worldSize);
        edges.clear();
        for (int r = 0; r < worldSize; ++r) {
            std::vector<int> neighbors;
            int n1 = (r - 1 + worldSize) % worldSize;
            int n2 = (r + 1) % worldSize;
            int n3 = (r - 2 + worldSize) % worldSize;
            int n4 = (r + 2) % worldSize;

            neighbors.push_back(n1);
            if (n2 != n1)
                neighbors.push_back(n2);
            if (n3 != n1 && n3 != n2)
                neighbors.push_back(n3);
            if (n4 != n1 && n4 != n2 && n4 != n3)
                neighbors.push_back(n4);
            for (int nb : neighbors) {
                edges.push_back(nb);
            }
            index[r] = static_cast<int>(edges.size());
        }
        MPI_Graph_create(MPI_COMM_WORLD, worldSize, index.data(), edges.data(), /*reorder=*/0, &graphComm);
    }

    if (graphComm != MPI_COMM_NULL) {
        int graphRank; MPI_Comm_rank(graphComm, &graphRank);
        int neighborCount = 0;
        MPI_Graph_neighbors_count(graphComm, graphRank, &neighborCount);
        std::vector<int> neighborList(static_cast<size_t>(neighborCount));
        MPI_Graph_neighbors(graphComm, graphRank, neighborCount, neighborList.data());
        std::cout << "GRAPH,worldRank=" << worldRank << ",graphRank=" << graphRank
            << ",neighborsCount=" << neighborCount << ",neighbors=";
        for (size_t i = 0; i < neighborList.size(); ++i) {
            if (i)
                std::cout << ";";
            std::cout << neighborList[i];
        }
        std::cout << std::endl;
    }
    else {
        if (worldRank == 0)
            std::cout << "GRAPH,creation_failed" << std::endl;
    }

    double avgTimeGraph = -1.0;
    finalGlobal = 0.0;
    if (graphComm != MPI_COMM_NULL) {
        avgTimeGraph = measureAllreduceAvg(graphComm, numIterations, finalGlobal);
    }
    if (worldRank == 0) {
        std::ostringstream oss;
        oss << "MPI_12,graph,0,0," << worldSize << ","
            << (graphComm != MPI_COMM_NULL ? "1" : "0") << ","
            << std::fixed << std::setprecision(6) << avgTimeGraph << "," << std::setprecision(12) << finalGlobal;
        std::cout << oss.str() << std::endl;
    }

    // --- 4) Star topology (center = rank 0 connected to all others) ---
    MPI_Comm starComm = MPI_COMM_NULL;
    {
        std::vector<int> starIndex(worldSize);
        std::vector<int> starEdges;
        for (int r = 0; r < worldSize; ++r) {
            if (r == 0) {
                for (int nb = 1; nb < worldSize; ++nb) {
                    starEdges.push_back(nb);
                }
            }
            else {
                starEdges.push_back(0);
            }
            starIndex[r] = static_cast<int>(starEdges.size());
        }
        MPI_Graph_create(MPI_COMM_WORLD, worldSize, starIndex.data(), starEdges.data(), /*reorder=*/0, &starComm);
    }

    if (starComm != MPI_COMM_NULL) {
        int starRank; MPI_Comm_rank(starComm, &starRank);
        int neighborCount = 0;
        MPI_Graph_neighbors_count(starComm, starRank, &neighborCount);
        std::vector<int> neighborList(static_cast<size_t>(neighborCount));
        MPI_Graph_neighbors(starComm, starRank, neighborCount, neighborList.data());
        std::cout << "STAR,worldRank=" << worldRank << ",starRank=" << starRank
            << ",neighborsCount=" << neighborCount << ",neighbors=";
        for (size_t i = 0; i < neighborList.size(); ++i) {
            if (i) std::cout << ";";
            std::cout << neighborList[i];
        }
        std::cout << std::endl;
    }
    else {
        if (worldRank == 0)
            std::cout << "STAR,creation_failed" << std::endl;
    }

    double avgTimeStar = -1.0;
    finalGlobal = 0.0;
    if (starComm != MPI_COMM_NULL) {
        avgTimeStar = measureAllreduceAvg(starComm, numIterations, finalGlobal);
    }
    if (worldRank == 0) {
        std::ostringstream oss;
        oss << "MPI_12,star,0,0," << worldSize << ","
            << (starComm != MPI_COMM_NULL ? "1" : "0") << ","
            << std::fixed << std::setprecision(6) << avgTimeStar << "," << std::setprecision(12) << finalGlobal;
        std::cout << oss.str() << std::endl;
    }

    if (cartComm != MPI_COMM_NULL)
        MPI_Comm_free(&cartComm);
    if (torusComm != MPI_COMM_NULL)
        MPI_Comm_free(&torusComm);
    if (graphComm != MPI_COMM_NULL)
        MPI_Comm_free(&graphComm);
    if (starComm != MPI_COMM_NULL)
        MPI_Comm_free(&starComm);

    MPI_Finalize();
    return 0;
}
```
