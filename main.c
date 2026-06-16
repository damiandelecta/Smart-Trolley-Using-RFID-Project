#include <lpc21xx.h>
#include <string.h>

void delay_ms(unsigned int ms);
void LCD_COMMAND(unsigned char cmd);
void LCD_DATA(unsigned char d);
void LCD_INIT(void);
void LCD_STRING(char *s);
void LCD_INT(int n);
void LCD_PRICE(void);
void RESTORE_LINE(void);
void read_rfid(char* tag);
void interrupt_init(void);
void config(void);

#define LCD_D 0Xf<<4
#define RS 1<<8
#define E  1<<9

#define MODE_IDLE 0
#define MODE_ADD 1
#define MODE_REMOVE 2
#define MODE_TOTAL 3

volatile int current_mode = MODE_IDLE;
int PEN_PRICE = 10, BOOK_PRICE = 20;
int PEN_TOTAL = 0, BOOK_TOTAL = 0, TOTAL = 0;
char tag[16];
char STORED_PEN[15] = "0600676AD5DE";
char STORED_BOOK[15] = "060067882FC6";

void EINT0_ISR(void) __irq
{
    EXTINT = 0x01;
    current_mode = MODE_ADD;  
    VICVectAddr = 0;
}

void EINT1_ISR(void) __irq
{
    EXTINT = 0x02;
    current_mode = MODE_REMOVE;
    VICVectAddr = 0;
}

void EINT2_ISR(void) __irq
{
    EXTINT = 0x04;
    current_mode = MODE_TOTAL;
    VICVectAddr = 0;
}

int main()
{
    LCD_INIT();
config();
interrupt_init();
   
    LCD_COMMAND(0x80);
    LCD_STRING("SMART TROLLEY");
LCD_COMMAND(0XC0);
LCD_STRING("USING RFID");
delay_ms(2000);


    LCD_COMMAND(0X01);
delay_ms(10);
RESTORE_LINE();
    LCD_PRICE();
   

    while(1) {
        if (current_mode == MODE_ADD) {
            LCD_COMMAND(0x80);
LCD_COMMAND(0X01);
            LCD_STRING("ADDING MODE  ");
delay_ms(1000);
LCD_COMMAND(0X01);
            read_rfid(tag);
            if(strcmp(tag, STORED_PEN) == 0)
    PEN_TOTAL += PEN_PRICE;
else if (strcmp(tag, STORED_BOOK) == 0)
{
BOOK_TOTAL += BOOK_PRICE;
}
            TOTAL = PEN_TOTAL + BOOK_TOTAL;
            LCD_PRICE();
            RESTORE_LINE();
            current_mode = MODE_IDLE;
        }
        if (current_mode == MODE_REMOVE)
{
            LCD_COMMAND(0x80);
LCD_COMMAND(0X01);
            LCD_STRING("REMOVING MODE");
delay_ms(1000);
LCD_COMMAND(0X01);

            read_rfid(tag);
            if(strcmp(tag, STORED_PEN) == 0 && PEN_TOTAL >= PEN_PRICE) { PEN_TOTAL -= PEN_PRICE; }
            else if (strcmp(tag, STORED_BOOK) == 0 && BOOK_TOTAL >= BOOK_PRICE) { BOOK_TOTAL -= BOOK_PRICE; }
            TOTAL = PEN_TOTAL + BOOK_TOTAL;
            LCD_PRICE();
            RESTORE_LINE();
            current_mode = MODE_IDLE;
        }
        if (current_mode == MODE_TOTAL)
{
            LCD_COMMAND(0xC0);
LCD_COMMAND(0X01);
            LCD_STRING("TOTAL AMOUNT ");
            TOTAL = PEN_TOTAL + BOOK_TOTAL;
            LCD_INT(TOTAL);
            delay_ms(2000);
LCD_COMMAND(0X01);

            LCD_STRING("WELCOME");
            current_mode = MODE_IDLE;
        }
    }
}

void delay_ms(unsigned int ms) {
    T0PR = 15000-1;
    T0TCR = 0X01;
    while(T0TC < ms);
    T0TCR = 0X03;
    T0TCR = 0X00;
}

void LCD_INIT(void) {
    IODIR0 |= LCD_D | RS | E;
    LCD_COMMAND(0x01);
    LCD_COMMAND(0x02);
    LCD_COMMAND(0x0C);
    LCD_COMMAND(0x28);
}

void LCD_COMMAND(unsigned char cmd) {
    IOCLR0 = LCD_D;
    IOSET0 = (cmd & 0Xf0) << 0;
    IOCLR0 = RS;
    IOSET0 = E;
    delay_ms(2);
    IOCLR0 = E;
    IOCLR0 = LCD_D;
    IOSET0 = (cmd & 0X0f) << 4;
    IOCLR0 = RS;
    IOSET0 = E;
    delay_ms(2);
    IOCLR0 = E;
}

void LCD_DATA(unsigned char d) {
    IOCLR0 = LCD_D;
    IOSET0 = (d & 0xf0) << 0;
    IOSET0 = RS;
    IOSET0 = E;
    delay_ms(2);
    IOCLR0 = E;
    IOCLR0 = LCD_D;
    IOSET0 = (d & 0x0f) << 4;
    IOSET0 = RS;
    IOSET0 = E;
    delay_ms(2);
    IOCLR0 = E;
}

void LCD_STRING(char *s) {
    while(*s) LCD_DATA(*s++);
}

void LCD_INT(int n) {
    LCD_DATA((n/10)+48);
    LCD_DATA((n%10)+48);
}

void LCD_PRICE() {
    LCD_COMMAND(0XC0);
    LCD_INT(PEN_TOTAL);
    LCD_COMMAND(0XC5);
    LCD_INT(BOOK_TOTAL);
    LCD_COMMAND(0XCB);
    LCD_INT(TOTAL);
}

void RESTORE_LINE() {
    LCD_COMMAND(0X80);
    LCD_STRING("Pen");
    LCD_COMMAND(0X85);
    LCD_STRING("Book");
    LCD_COMMAND(0X8B);
    LCD_STRING("Total");
}

void config(void) {
    PINSEL0 |= 0x00000005;
    U0LCR = 0X83;
    U0DLL = 97;
    U0DLM = 0;
    U0LCR = 0X03;
}

void read_rfid(char* tag) {
    int i = 0;
    while(i < 12) {
        while((U0LSR & 1) == 0);
        tag[i] = U0RBR;
        i++;
    }
    tag[12] = '\0';
}

void interrupt_init(void) {
    PINSEL1 |= 0X01;
    PINSEL0 |= 0x20000000;
PINSEL0 |= 0X80000000;
    VICIntSelect = 0;
    VICVectCntl0 = (0x20) | 14;
    VICVectAddr0 = (unsigned long)EINT0_ISR;
    VICVectCntl1 = (0x20) | 15;
    VICVectAddr1 = (unsigned long)EINT1_ISR;
    VICVectCntl2 = (0x20) | 16;
    VICVectAddr2 = (unsigned long)EINT2_ISR;
    EXTMODE = 0X07;
EXTPOLAR = 0X00;
    VICIntEnable = (1<<14) | (1<<15) | (1<<16);
}
