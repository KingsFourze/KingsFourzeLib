#ifndef KINGSFOURZE_LIB_COLLECTIONS_RINGBUFFER_HPP
#define KINGSFOURZE_LIB_COLLECTIONS_RINGBUFFER_HPP

#include <iostream>
#include <atomic>

namespace KingsFourzeLib { namespace Collections {

/**
 * A lock-free ring buffer implementation for single producer and single consumer.
 * The producer and consumer counters are aligned to avoid false sharing.
 * The buffer size must be a power of 2 for the masking to work correctly.
 */
template <typename T, const size_t BuffSize = 256, const size_t Alignment = 64>
class RingBuffer {
private:
    struct DataContiner {
        alignas(Alignment) volatile size_t next_producer_counter_;
        T data;

        DataContiner() : next_producer_counter_(0) {}
    };

    constexpr static size_t kBuffMask = BuffSize - 1;

    DataContiner buffer_[BuffSize];
    alignas(Alignment) size_t producer_counter_;
    alignas(Alignment) size_t consumer_counter_;

#if not defined(NDEBUG)
    bool peeked_;
#endif
    
public:
    RingBuffer() : producer_counter_(0), consumer_counter_(0) {
        // check if the buffer size is a power of 2
        size_t activated_bit_counts = 0;
        for (size_t i = 0; i < sizeof(BuffSize) * 8; ++i) {
            if (BuffSize & (1 << i)) ++activated_bit_counts;
        }
        if (activated_bit_counts != 1) {
            throw std::runtime_error("The buffer size must be a power of 2.");
        }
        
        // initialize the buffer
        for (size_t i = 0; i < BuffSize; ++i) {
            buffer_[i] = DataContiner();
        }
    }

    /* Constructor Methods */

    /**
     * Push an item to the buffer. (copy version)
     */
    __always_inline void push(const T& item) {
        const size_t current_producer_counter = producer_counter_;
        DataContiner& container = buffer_[current_producer_counter & kBuffMask];

        // copy the item to the buffer
        container.data = item;
        std::atomic_thread_fence(std::memory_order_release);
        // update the producer counter
        producer_counter_ = container.next_producer_counter_ = current_producer_counter + 1;
    }
    
    /**
     * Push an item to the buffer. (move version)
     */
    __always_inline void push(T&& item) {
        const size_t current_producer_counter = producer_counter_;
        DataContiner& container = buffer_[current_producer_counter & kBuffMask];

        // move the item to the buffer
        container.data = std::move(item);
        std::atomic_thread_fence(std::memory_order_release);
        // update the producer counter
        producer_counter_ = container.next_producer_counter_ = current_producer_counter + 1;
    }

    /**
     * Get the next write buffer for the producer to write directly. (zero-copy version)
     */
    __always_inline T* get_write_buffer() {
        const size_t current_producer_counter = producer_counter_;
        DataContiner& container = buffer_[current_producer_counter & kBuffMask];
        // return the item ptr for the producer to write directly
        return &container.data;
    }

    /**
     * Update the producer counter after writing to the buffer directly. (zero-copy version)
     */
    __always_inline void push() {
        const size_t current_producer_counter = producer_counter_;
        DataContiner& container = buffer_[current_producer_counter & kBuffMask];
        std::atomic_thread_fence(std::memory_order_release);
        // update the producer counter
        producer_counter_ = container.next_producer_counter_ = current_producer_counter + 1;
    }

    /**
     * Emplace an item to the buffer. (construct in place)
     */
    template <typename... Args> __always_inline void emplace(Args&&... args) {
        const size_t current_producer_counter = producer_counter_;
        DataContiner& container = buffer_[current_producer_counter & kBuffMask];

        // construct the item in place
        new (&container.data) T(std::forward<Args>(args)...);
        std::atomic_thread_fence(std::memory_order_release);
        // update the producer counter
        producer_counter_ = container.next_producer_counter_ = current_producer_counter + 1;
    }

    /* Consumer Methods */

    /**
     * Try to pop an item from the buffer.
     * 
     * @param item the output parameter to store the popped item. !!! Please note that the item is invalid if the function returns false !!!
     * @return `true` if an item is popped successfully, `false` if the buffer is empty.
     */
    __always_inline bool pop(T& item) {
        DataContiner& container = buffer_[consumer_counter_ & kBuffMask];
        // check if the producer has produced an item for the consumer
        if (container.next_producer_counter_ != consumer_counter_ + 1)
            return false;
        std::atomic_thread_fence(std::memory_order_acquire);
        // move the item to the output parameter
        item = std::move(container.data);
        // call the destructor of the item
        container.data.~T();
        // update the consumer counter
        ++consumer_counter_;
        return true;
    }

    /**
     * Try peek the next item ptr in the buffer without popping it.
     * @return the item ptr if the producer has produced an item for the consumer, `nullptr` if the buffer is empty.
     */
    __always_inline T* peek() {
        DataContiner& container = buffer_[consumer_counter_ & kBuffMask];
        // check if the producer has produced an item for the consumer
        if (container.next_producer_counter_ != consumer_counter_ + 1)
            return nullptr;
        std::atomic_thread_fence(std::memory_order_acquire);
#if not defined(NDEBUG)
        // return the item ptr without updating the consumer counter
        peeked_ = true;
#endif
        return &container.data;
    }
    
    /**
     * Pop the next item from the buffer after a peek without returning it.
     */
    __always_inline void pop() {
#if not defined(NDEBUG)
        // check if the item has been peeked, if not throw an exception since the item is invalid to pop
        if (!peeked_)
            throw std::runtime_error("The item is invalid to pop since it has not been peeked.");
        peeked_ = false;
#endif
        // call the destructor of the item
        buffer_[consumer_counter_ & kBuffMask].data.~T();
        // update the consumer counter
        ++consumer_counter_;
    }

    /**
     * Check if the buffer is empty.
     * @return `true` if the buffer is empty, `false` otherwise.
     */
    __always_inline bool empty() const {
        return buffer_[consumer_counter_ & kBuffMask].next_producer_counter_ != consumer_counter_ + 1;
    }
};

}}

#endif // KINGSFOURZE_LIB_COLLECTIONS_RINGBUFFER_HPP