#ifndef ALETHEIA_INDEX_ITERATOR_H
#define ALETHEIA_INDEX_ITERATOR_H

#include "BPlusTree.h"
#include "SlottedPage.h"

namespace aion {
namespace storage {

    template <typename KeyType, typename ValueType>
    class IndexIterator {
    private:
        PageManager& pm_;
        PageID current_page_id_;
        int current_slot_;

        Frame* current_frame_;
        LeafNode<KeyType, ValueType>* current_node_;

    public:
        IndexIterator(PageManager& pm, PageID start_page, int start_slot)
            : pm_(pm), current_page_id_(start_page), current_slot_(start_slot), current_frame_(nullptr), current_node_(nullptr) {

            if (current_page_id_ != INVALID_PAGE_ID) {
                load_current();
            }
        }

        ~IndexIterator() {
            release();
        }

        bool is_valid() const {
            return current_page_id_ != INVALID_PAGE_ID;
        }

        // Dereference
        std::pair<KeyType, ValueType> operator*() {
            if (!is_valid()) throw std::out_of_range("Iterator Invalid");
            return { current_node_->key_at(current_slot_), current_node_->value_at(current_slot_) };
        }

        // Increment
        IndexIterator& operator++() {
            if (!is_valid()) return *this;

            current_slot_++;
            if (current_slot_ >= current_node_->size()) {
                // Move to next page
                PageID next = current_node_->header()->next_sibling;
                release();

                if (next != INVALID_PAGE_ID) {
                    current_page_id_ = next;
                    current_slot_ = 0;
                    load_current();
                } else {
                    current_page_id_ = INVALID_PAGE_ID;
                }
            }
            return *this;
        }

    private:
        void load_current() {
            current_frame_ = &pm_.fetchPage(current_page_id_);
            current_node_ = new LeafNode<KeyType, ValueType>(current_frame_->data);
        }

        void release() {
            if (current_frame_) {
                delete current_node_;
                pm_.unpinPage(current_page_id_, false);
                current_frame_ = nullptr;
                current_node_ = nullptr;
            }
        }
    };

} // namespace storage
} // namespace aion

#endif // ALETHEIA_INDEX_ITERATOR_H
