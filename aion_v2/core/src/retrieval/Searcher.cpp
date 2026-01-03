#include <vector>
#include <algorithm>
#include "../../include/AletheiaIndex.h"

namespace aion {
namespace retrieval {

    class Searcher {
    public:
        std::vector<uint64_t> boolean_and(const std::vector<uint64_t>& list_a, const std::vector<uint64_t>& list_b) {
            std::vector<uint64_t> result;
            // Galloping Search (Simplified to Linear for prototype)
            size_t i = 0, j = 0;
            while (i < list_a.size() && j < list_b.size()) {
                if (list_a[i] == list_b[j]) {
                    result.push_back(list_a[i]);
                    i++; j++;
                } else if (list_a[i] < list_b[j]) {
                    i++;
                } else {
                    j++;
                }
            }
            return result;
        }
    };

}
}
