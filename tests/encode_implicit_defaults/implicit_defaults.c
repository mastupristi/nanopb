/* Tests for PB_ENCODE_IMPLICIT_DEFAULTS: proto3 singular fields without
 * has_ field are encoded also when they have their default value. */

#include <string.h>
#include <pb_encode.h>
#include <pb_decode.h>
#include <unittests.h>
#include "implicit_defaults.pb.h"

int main()
{
    int status = 0;

    COMMENT("A zero field is encoded as tag and value")
    {
        uint8_t buf[16];
        pb_ostream_t stream = pb_ostream_from_buffer(buf, sizeof(buf));
        OneField msg = OneField_init_zero;

        TEST(pb_encode(&stream, OneField_fields, &msg));
        TEST(stream.bytes_written == 2);
        TEST(buf[0] == 0x08 && buf[1] == 0x00);
    }

    COMMENT("Zero values overwrite the destination with PB_DECODE_NOINIT")
    {
        uint8_t buf[128];
        size_t msglen;

        {
            pb_ostream_t stream = pb_ostream_from_buffer(buf, sizeof(buf));
            TestMessage msg = TestMessage_init_zero;
            TEST(pb_encode(&stream, TestMessage_fields, &msg));
            msglen = stream.bytes_written;
        }

        {
            pb_istream_t stream = pb_istream_from_buffer(buf, msglen);
            TestMessage msg = TestMessage_init_zero;

            /* Values of the application before the decode */
            msg.int_value = 5;
            msg.float_value = 1.5f;
            msg.bool_value = true;
            msg.enum_value = Mode_MODE_ONE;
            strcpy(msg.string_value, "abc");
            msg.bytes_value.size = 2;
            msg.bytes_value.bytes[0] = 1;
            msg.bytes_value.bytes[1] = 2;
            msg.sub.value = 7;

            TEST(pb_decode_ex(&stream, TestMessage_fields, &msg, PB_DECODE_NOINIT));
            TEST(msg.int_value == 0);
            TEST(msg.float_value == 0.0f);
            TEST(msg.bool_value == false);
            TEST(msg.enum_value == Mode_MODE_ZERO);
            TEST(msg.string_value[0] == '\0');
            TEST(msg.bytes_value.size == 0);
            TEST(msg.sub.value == 0);
        }
    }

    COMMENT("A field that is not in the message keeps its value with PB_DECODE_NOINIT")
    {
        uint8_t buf[16];
        size_t msglen;

        {
            /* OneField has the same tag 1 as TestMessage.int_value */
            pb_ostream_t stream = pb_ostream_from_buffer(buf, sizeof(buf));
            OneField msg = OneField_init_zero;
            TEST(pb_encode(&stream, OneField_fields, &msg));
            msglen = stream.bytes_written;
        }

        {
            pb_istream_t stream = pb_istream_from_buffer(buf, msglen);
            TestMessage msg = TestMessage_init_zero;
            msg.int_value = 5;
            msg.bool_value = true;

            TEST(pb_decode_ex(&stream, TestMessage_fields, &msg, PB_DECODE_NOINIT));
            TEST(msg.int_value == 0);
            TEST(msg.bool_value == true);
        }
    }

    COMMENT("All singular fields are encoded, an empty array is not")
    {
        uint8_t buf[128];
        pb_ostream_t stream = pb_ostream_from_buffer(buf, sizeof(buf));
        TestMessage msg = TestMessage_init_zero;

        /* int 2 + float 5 + bool 2 + enum 2 + string 2 + bytes 2
         * + sub 4 (tag, length, int 2) = 19 bytes, no bytes for the array */
        TEST(pb_encode(&stream, TestMessage_fields, &msg));
        TEST(stream.bytes_written == 19);
    }

    if (status != 0)
        fprintf(stdout, "\n\nSome tests FAILED!\n");

    return status;
}
