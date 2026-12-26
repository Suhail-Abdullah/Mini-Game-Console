#include "OLED_Abdullah.h"
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
const unsigned char font[36][7] = {
    {14,17,17,17,17,17,14},
    {4,12,4,4,4,4,14},
    {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2},
    {31,16,16,30,1,17,14},
    {6,8,16,30,17,17,14},
    {31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14},
    {14,17,17,15,1,2,12},
    {14,17,17,31,17,17,17},
    {30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31},
    {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15},
    {17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14},
    {7,2,2,2,18,18,12},
    {17,18,20,24,20,18,17},
    {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},
    {17,25,21,19,17,17,17},
    {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13},
    {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30},
    {31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4},
    {17,17,17,17,21,21,10},
    {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},
    {31,1,2,4,8,16,31}
};

OLED::OLED()
{
    connection = -1;
    OLED_clear();
}

OLED::~OLED()
{
    OLED_close();
}

void OLED::OLED_clear()
{
    for (int i = 0; i < 1024; i++)
    {
        buffer[i] = 0;
    }
}

void OLED::OLED_close()
{
    if (connection >= 0)
    {
        ::close(connection);//don't forget "::close" is a command form linux to i2c
        connection = -1;
    }
}//i keep forgetting:)

bool OLED::OLED_command(unsigned char command)
{
    if (connection < 0)
    {
        return false;
    }

    unsigned char packet[2];

    packet[0] = 0x00;//tells the i2c the following byte is a command
    packet[1] = command;//this is the command :)
    //0xAF command is to turn the display on, 0x40 this tells or identify the following bytes as display data
    return write(connection, packet, 2) == 2;//hey linux transmit the packet and
}

bool OLED::OLED_data(const unsigned char* data, int count)
{
    //data points to the first byte I want to sned, and copy specifies how many byts to copy
    if (connection < 0 || data == nullptr || count < 1 || count > 128)
    {
        return false;
    }

    unsigned char packet[129];

    packet[0] = 0x40;

    for (int i = 0; i < count; i++)
    {
        packet[i + 1] = data[i];//reserve position zero for the command 0x40
    }

    return write(connection, packet, count + 1) == count + 1;//if the complete packet is written then let it be true
}

bool OLED::OLED_init(int address)
{
    OLED_close();

    connection = open("/dev/i2c-1", O_RDWR);//OPEN() opens the pi i2c bus,and O_RDWR means read/write access

    if (connection < 0)
    {
        return false;
    }

    if (ioctl(connection, I2C_SLAVE, address) < 0)//ioctl() selects the OLED’s I²C address on that bus
    {
        OLED_close();
        return false;
    }
    //the lines below are containing the configuration bytes and some are bytes/commands
    const unsigned char settings[] = {
        0xFD, 0x12,
        0xAE,//disable the display
        0xD5, 0x70,
        0xA8, 0x3F,
        0xD3, 0x00,
        0x40,
        0xA1,
        0xC8,
        0xDA, 0x12,
        0x81, 0x7F,
        0xD9, 0x22,
        0xDB, 0x34,
        0x20, 0x02,
        0x2E,
        0xA4,
        0xA6
    };

    int count = sizeof(settings) / sizeof(settings[0]);

    for (int i = 0; i < count; i++)
    {
        if (!OLED_command(settings[i]))
        {
            OLED_close();
            return false;
        }
    }

    OLED_clear();

    if (!OLED_update() || !OLED_command(0xAF))
    {
        OLED_close();
        return false;
    }

    return true;
}

void OLED::OLED_pixel(int x, int y, bool on)
{
    if (x < 0 || x >= 128 || y < 0 || y >= 64)
    {
        return;
    }

    int index = (y / 8) * 128 + x;
    unsigned char mask = 1 << (y % 8);

    if (on)
    {
        buffer[index] |= mask;
    }
    else
    {
        buffer[index] &= ~mask;
    }
}

bool OLED::OLED_update()
{
    for (int page = 0; page < 8; page++)
    {
        if (!OLED_command(0xB0 + page))
        {
            return false;
        }

        if (!OLED_command(0x00))
        {
            return false;
        }

        if (!OLED_command(0x10))
        {
            return false;
        }

        if (!OLED_data(&buffer[page * 128], 128))
        {
            return false;
        }
    }

    return true;
}

void OLED::OLED_rectangle(int x, int y, int width, int height, bool filled)
{
    if (width <= 0 || height <= 0 || width > 128 || height > 64)
    {
        return;
    }

    for (int row = 0; row < height; row++)
    {
        for (int column = 0; column < width; column++)
        {
            if (filled ||
                row == 0 ||
                row == height - 1 ||
                column == 0 ||
                column == width - 1)
            {
                OLED_pixel(x + column, y + row);
            }
        }
    }
}

void OLED::OLED_character(int x, int y, char value, int size)
{
    if (x < 0 || x >= 128 || y < 0 || y >= 64 ||
        size < 1 || size > 8)
    {
        return;
    }

    if (value >= 'a' && value <= 'z')
    {
        value = value - 'a' + 'A';
    }

    int index = -1;

    if (value >= '0' && value <= '9')
    {
        index = value - '0';
    }
    else if (value >= 'A' && value <= 'Z')
    {
        index = value - 'A' + 10;
    }

    for (int row = 0; row < 8; row++)
    {
        for (int column = 0; column < 6; column++)
        {
            bool on = false;

            if (index >= 0 && row < 7 && column < 5)
            {
                on = (font[index][row] &
                      (1 << (4 - column))) != 0;
            }

            for (int dy = 0; dy < size; dy++)
            {
                for (int dx = 0; dx < size; dx++)
                {
                    OLED_pixel(
                        x + column * size + dx,
                        y + row * size + dy,
                        on
                    );
                }
            }
        }
    }
}

void OLED::OLED_text(int x, int y, const char* text, int size)
{
    if (text == nullptr || x < 0 || y < 0 || y >= 64 ||
        size < 1 || size > 8)
    {
        return;
    }

    for (int i = 0; text[i] != '\0' && x < 128; i++)
    {
        OLED_character(x, y, text[i], size);
        x += 6 * size;
    }
}
