#include <assert.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

void wakeup_controller(void)
{
}

#include "../serv.c"

static void write_all(int fd, const void *buffer, size_t length)
{
    const uint8_t *cursor = buffer;

    while (length > 0) {
        ssize_t written = write(fd, cursor, length);
        assert(written > 0);
        cursor += written;
        length -= (size_t)written;
    }
}

static size_t make_packet(uint8_t *buffer, uint16_t message_id, uint16_t length)
{
    header_t header = {
        .cmd_ack = GET_INFO_CMD,
        .msg_id = message_id,
        .length = length,
    };

    memcpy(buffer, &header, sizeof(header));
    memset(buffer + sizeof(header), (uint8_t)message_id, length);
    return sizeof(header) + length;
}

static void test_two_maximum_packets(void)
{
    int sockets[2];
    pico_ctx_t ctx = {0};
    uint8_t input[sizeof(packet_t) * 2];
    size_t first_length;
    size_t second_length;

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    ctx.fd = sockets[1];
    first_length = make_packet(input, 1, MAX_DATA_LEN);
    second_length = make_packet(input + first_length, 2, MAX_DATA_LEN);
    assert(first_length + second_length == sizeof(input));

    write_all(sockets[0], input, sizeof(input));
    assert(receive_packets(&ctx) == 2);
    assert(ctx.recv_len == 0);

    close(sockets[0]);
    close(sockets[1]);
}

static void test_fragmented_packet(void)
{
    int sockets[2];
    pico_ctx_t ctx = {0};
    uint8_t input[sizeof(header_t) + 8];
    size_t length = make_packet(input, 3, 8);

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    ctx.fd = sockets[1];

    write_all(sockets[0], input, sizeof(header_t) + 2);
    assert(receive_packets(&ctx) == 0);
    assert(ctx.recv_len == sizeof(header_t) + 2);

    write_all(sockets[0], input + sizeof(header_t) + 2,
              length - sizeof(header_t) - 2);
    assert(receive_packets(&ctx) == 1);
    assert(ctx.recv_len == 0);

    close(sockets[0]);
    close(sockets[1]);
}

static void test_rejects_oversized_payload(void)
{
    int sockets[2];
    pico_ctx_t ctx = {0};
    header_t header = {
        .cmd_ack = GET_INFO_CMD,
        .msg_id = 4,
        .length = MAX_DATA_LEN + 1,
    };

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    ctx.fd = sockets[1];
    write_all(sockets[0], &header, sizeof(header));
    assert(receive_packets(&ctx) == -1);

    close(sockets[0]);
    close(sockets[1]);
}

int main(void)
{
    packet_ringbuf_init();
    test_two_maximum_packets();
    packet_ringbuf_init();
    test_fragmented_packet();
    packet_ringbuf_init();
    test_rejects_oversized_payload();
    puts("receive tests passed");
    return 0;
}
