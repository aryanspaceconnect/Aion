#include "../include/WAL.h"
#include <iostream>

namespace aion {
namespace storage {

    class RecoveryManager {
    public:
        void recover(WAL& wal) {
            // 1. Analysis
            std::cout << "[Recovery] Analyzing Log..." << std::endl;

            // 2. Redo
            std::cout << "[Recovery] Redoing Updates..." << std::endl;

            // 3. Undo
            std::cout << "[Recovery] Undoing Aborted Txns..." << std::endl;
        }
    };

}
}
