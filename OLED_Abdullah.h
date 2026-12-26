#ifndef OLED_H
#define OLED_H

class OLED
{
public:
    OLED();
    ~OLED();
    void OLED_character(int x, int y, char value, int size = 1);
    void OLED_text(int x, int y, const char* text, int size = 1);
    void OLED_rectangle(int x, int y, int width, int height, bool filled = false);
    bool OLED_init(int address = 0x3C);
    void OLED_clear();
    void OLED_pixel(int x, int y, bool on = true);
    bool OLED_update();
    void OLED_close();

private:
    int connection;
    unsigned char buffer[1024];

    bool OLED_command(unsigned char command);
    bool OLED_data(const unsigned char* data, int count);
};

#endif
