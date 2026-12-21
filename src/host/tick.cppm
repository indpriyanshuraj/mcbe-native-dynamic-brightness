module;

#include <pl/Logger.hpp>

export module dynbright.tick;

export namespace dynbright::host {

// dayTicks -1 and clockAvailable false mean the clock could not be read;
// dimensionId -1 means the dimension could not be read.
using TickCallback = void (*)(int dimensionId, int dayTicks, bool clockAvailable);

bool startTicking(pl::log::Logger& logger, TickCallback callback);
void stopTicking();

}  // namespace dynbright::host
