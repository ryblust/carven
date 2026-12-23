#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

#include <chrono>
#include <thread>

int main(int argc, char** argv) {
    if (argc != 4) return 2;
    const int lock = open(argv[1], O_CREAT | O_CLOEXEC | O_RDWR, 0600);
    if (lock < 0 || flock(lock, LOCK_EX | LOCK_NB) != 0) return 1;
    const int ready = open(argv[2], O_CREAT | O_EXCL | O_WRONLY, 0600);
    if (ready < 0) return 1;
    close(ready);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(70);
    while (access(argv[3], F_OK) != 0) {
        if (std::chrono::steady_clock::now() >= deadline) return 1;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    return close(lock) == 0 ? 0 : 1;
}
