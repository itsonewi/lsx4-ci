// SPDX-License-Identifier: GPL-2.0-or-later
// The public iOS snapshot does not include the embedded FEX prepared-pool
// implementation. The accelerator remains optional: the default Current CPU
// backend never calls these hooks. Report the pool as unavailable rather than
// linking a partially reconstructed FEX runtime.
#include <cstddef>

extern "C" bool LSX4PrepareFexPool(std::size_t) {
    return false;
}

extern "C" bool LSX4WaitFexDetached() {
    return true;
}

extern "C" std::size_t LSX4FexPreparedPoolCapacityBytes() {
    return 0;
}

extern "C" std::size_t LSX4FexPreparedPoolConsumedBytes() {
    return 0;
}
