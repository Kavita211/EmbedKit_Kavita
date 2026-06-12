#include <stdio.h>
#include <stdint.h>

// buffer size - keeping it 8 as mentioned in the problem
// has to be power of 2 for the bitwise trick to work
#define BUFFER_SIZE 8

// error codes
#define RB_OK    0
#define RB_FAIL -1

// the main struct - holds the array and two index trackers
typedef struct {
    uint8_t buf[BUFFER_SIZE];
    uint8_t head;   // points to where next write will happen
    uint8_t tail;   // points to where next read will happen
    uint8_t count;  // tracks how many bytes are in the buffer right now
} RingBuffer;

// sets everything to zero / empty state
void rb_init(RingBuffer *rb)
{
    rb->head  = 0;
    rb->tail  = 0;
    rb->count = 0;
}

int rb_is_empty(RingBuffer *rb)
{
    return (rb->count == 0);
}

int rb_is_full(RingBuffer *rb)
{
    return (rb->count == BUFFER_SIZE);
}

uint8_t rb_count(RingBuffer *rb)
{
    return rb->count;
}

// write one byte into the buffer
// returns RB_FAIL if full so we dont overwrite old data
int rb_write(RingBuffer *rb, uint8_t data)
{
    if (rb_is_full(rb)) {
        return RB_FAIL;
    }

    rb->buf[rb->head] = data;

    // using & instead of % to wrap around
    // this works only because BUFFER_SIZE is a power of 2
    // on MCUs without a hardware divider, % becomes a slow division
    // but (x & (N-1)) is just a single AND instruction - much faster
    rb->head = (rb->head + 1) & (BUFFER_SIZE - 1);
    rb->count++;

    return RB_OK;
}

// read one byte from the buffer
// returns RB_FAIL if empty so we dont return garbage
int rb_read(RingBuffer *rb, uint8_t *out)
{
    if (rb_is_empty(rb)) {
        return RB_FAIL;
    }

    *out = rb->buf[rb->tail];
    rb->tail = (rb->tail + 1) & (BUFFER_SIZE - 1);
    rb->count--;

    return RB_OK;
}

int main(void)
{
    RingBuffer rb;
    rb_init(&rb);

    uint8_t val;
    int res;

    // step 1 - write 8 bytes one by one
    uint8_t initial_data[] = {0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48};
    int i;
    for (i = 0; i < 8; i++) {
        res = rb_write(&rb, initial_data[i]);
        if (res == RB_OK) {
            printf("[WRITE] 0x%02X -> OK (count=%d)", initial_data[i], rb_count(&rb));
            if (rb_is_full(&rb)) {
                printf(" FULL");
            }
            printf("\n");
        }
    }

    // step 2 - try writing when full, should fail
    res = rb_write(&rb, 0x99);
    if (res == RB_FAIL) {
        printf("[WRITE] 0x99 -> FAIL (buffer full)\n");
    }

    // step 3 - read 3 bytes
    for (i = 0; i < 3; i++) {
        res = rb_read(&rb, &val);
        if (res == RB_OK) {
            printf("[READ]  -> 0x%02X (count=%d)\n", val, rb_count(&rb));
        }
    }

    // step 4 - write 3 new bytes into the freed slots
    uint8_t new_data[] = {0x49, 0x4A, 0x4B};
    for (i = 0; i < 3; i++) {
        res = rb_write(&rb, new_data[i]);
        if (res == RB_OK) {
            printf("[WRITE] 0x%02X -> OK (count=%d)", new_data[i], rb_count(&rb));
            if (rb_is_full(&rb)) {
                printf(" FULL");
            }
            printf("\n");
        }
    }

    // step 5 - read all 8 bytes out
    while (!rb_is_empty(&rb)) {
        res = rb_read(&rb, &val);
        if (res == RB_OK) {
            printf("[READ]  -> 0x%02X (count=%d)", val, rb_count(&rb));
            if (rb_is_empty(&rb)) {
                printf(" EMPTY");
            }
            printf("\n");
        }
    }

    // step 6 - try reading from empty buffer, should fail
    res = rb_read(&rb, &val);
    if (res == RB_FAIL) {
        printf("[READ]  (empty) -> FAIL (buffer empty)\n");
    }

    return 0;
}
