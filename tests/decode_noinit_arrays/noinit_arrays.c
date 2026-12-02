/* Tests for PB_DECODE_NOINIT_ARRAYS: an old message is decoded into the
 * new structure, which the application has filled with its defaults.
 * Also: a decoded string clears the end of the old value. */

#include <string.h>
#include <pb_encode.h>
#include <pb_decode.h>
#include <unittests.h>
#include "noinit_arrays.pb.h"

/* Encode an old message: field 'a' of each entry is 1, 2, 3 */
static size_t encode_v1(uint8_t *buf, size_t size)
{
    pb_ostream_t stream = pb_ostream_from_buffer(buf, size);
    MessageV1 msg = MessageV1_init_zero;
    pb_size_t i;

    for (i = 0; i < 3; i++)
        msg.entries[i].a = (int32_t)(i + 1);
    msg.has_group = true;
    msg.group.inner[0].a = 4;
    msg.group.inner[1].a = 5;

    if (!pb_encode(&stream, MessageV1_fields, &msg))
        return 0;
    return stream.bytes_written;
}

/* Application defaults: a different value of 'b' for each entry */
static void set_defaults(MessageV2 *msg)
{
    pb_size_t i;

    for (i = 0; i < 3; i++)
    {
        msg->entries[i].a = 100;
        msg->entries[i].b = (int32_t)(10 * (i + 1));
    }
    msg->has_group = true;
    msg->group.inner[0].a = 100;
    msg->group.inner[0].b = 40;
    msg->group.inner[1].a = 100;
    msg->group.inner[1].b = 50;
}

int main()
{
    int status = 0;
    uint8_t buf[128];
    size_t msglen = encode_v1(buf, sizeof(buf));

    TEST(msglen > 0);

    COMMENT("With PB_DECODE_NOINIT_ARRAYS a missing field keeps the value of its entry")
    {
        pb_istream_t stream = pb_istream_from_buffer(buf, msglen);
        MessageV2 msg = MessageV2_init_zero;
        set_defaults(&msg);

        TEST(pb_decode_ex(&stream, MessageV2_fields, &msg,
                          PB_DECODE_NOINIT | PB_DECODE_NOINIT_ARRAYS));
        TEST(msg.entries[0].a == 1 && msg.entries[0].b == 10);
        TEST(msg.entries[1].a == 2 && msg.entries[1].b == 20);
        TEST(msg.entries[2].a == 3 && msg.entries[2].b == 30);
        TEST(msg.group.inner[0].a == 4 && msg.group.inner[0].b == 40);
        TEST(msg.group.inner[1].a == 5 && msg.group.inner[1].b == 50);
    }

    COMMENT("Without PB_DECODE_NOINIT_ARRAYS the entries are initialized")
    {
        pb_istream_t stream = pb_istream_from_buffer(buf, msglen);
        MessageV2 msg = MessageV2_init_zero;
        set_defaults(&msg);

        TEST(pb_decode_ex(&stream, MessageV2_fields, &msg, PB_DECODE_NOINIT));
        TEST(msg.entries[0].a == 1 && msg.entries[0].b == 0);
        TEST(msg.entries[2].a == 3 && msg.entries[2].b == 0);
        TEST(msg.group.inner[1].a == 5 && msg.group.inner[1].b == 0);
    }

    COMMENT("pb_decode_ex() sets the stream from its flags, not from an earlier call")
    {
        pb_istream_t stream = pb_istream_from_buffer(buf, msglen);
        MessageV2 msg = MessageV2_init_zero;
        set_defaults(&msg);

        /* A stream object used before with PB_DECODE_NOINIT_ARRAYS */
        stream.noinit_arrays = true;
        TEST(pb_decode_ex(&stream, MessageV2_fields, &msg, PB_DECODE_NOINIT));
        TEST(msg.entries[0].a == 1 && msg.entries[0].b == 0);
        TEST(msg.group.inner[0].a == 4 && msg.group.inner[0].b == 0);
    }

    COMMENT("A decoded string clears the end of the old value after its terminator")
    {
        static const char expected[16] = "Sub";
        uint8_t namebuf[64];
        pb_ostream_t ostream = pb_ostream_from_buffer(namebuf, sizeof(namebuf));
        Names stored = Names_init_zero;
        Names msg = Names_init_zero;
        pb_istream_t stream;

        strcpy(stored.entries[0].name, "Sub");
        strcpy(stored.entries[1].name, "Sub");
        TEST(pb_encode(&ostream, Names_fields, &stored));

        /* Application defaults longer than the stored strings */
        strcpy(msg.entries[0].name, "Speaker Descr");
        strcpy(msg.entries[1].name, "Speaker Descr");
        stream = pb_istream_from_buffer(namebuf, ostream.bytes_written);
        TEST(pb_decode_ex(&stream, Names_fields, &msg,
                          PB_DECODE_NOINIT | PB_DECODE_NOINIT_ARRAYS));
        TEST(memcmp(msg.entries[0].name, expected, sizeof(expected)) == 0);
        TEST(memcmp(msg.entries[1].name, expected, sizeof(expected)) == 0);
    }

    COMMENT("pb_decode() clears the setting of the stream")
    {
        pb_istream_t stream = pb_istream_from_buffer(buf, msglen);
        MessageV2 msg = MessageV2_init_zero;

        stream.noinit_arrays = true;
        TEST(pb_decode(&stream, MessageV2_fields, &msg));
        TEST(!stream.noinit_arrays);
        TEST(msg.entries[1].a == 2 && msg.entries[1].b == 0);
    }

    if (status != 0)
        fprintf(stdout, "\n\nSome tests FAILED!\n");

    return status;
}
