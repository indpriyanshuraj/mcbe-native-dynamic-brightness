#include <cstdio>
#include <cstdlib>

int runEncodingChecks();
int runSettingsChecks();

int main() {
    const int failures = runEncodingChecks() + runSettingsChecks();
    if (failures == 0) {
        std::printf("all checks passed\n");
        return EXIT_SUCCESS;
    }
    std::printf("%d check(s) failed\n", failures);
    return EXIT_FAILURE;
}
