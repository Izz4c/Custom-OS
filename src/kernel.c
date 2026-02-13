#include <stdbool.h>      // Small header files to include basic c things
#include <stddef.h>
#include <stdint.h>

enum vga_color {
	VGA_COLOR_BLACK = 0,
	VGA_COLOR_BLUE = 1,
	VGA_COLOR_GREEN = 2,
	VGA_COLOR_CYAN = 3,
	VGA_COLOR_RED = 4,
	VGA_COLOR_MAGENTA = 5,
	VGA_COLOR_BROWN = 6,
	VGA_COLOR_LIGHT_GREY = 7,
	VGA_COLOR_DARK_GREY = 8,
	VGA_COLOR_LIGHT_BLUE = 9,
	VGA_COLOR_LIGHT_GREEN = 10,
	VGA_COLOR_LIGHT_CYAN = 11,
	VGA_COLOR_LIGHT_RED = 12,
	VGA_COLOR_LIGHT_MAGENTA = 13,
	VGA_COLOR_LIGHT_BROWN = 14,
	VGA_COLOR_WHITE = 15,
};
// Creates a vga_entry_color provided the vga foreground and background colors
static inline uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg) 
{
	return fg | bg << 4;
}

// Creates a vga_entry given a character and a vga_entry_color 
static inline uint16_t vga_entry(unsigned char uc, uint8_t color) 
{
	return (uint16_t) uc | (uint16_t) color << 8;
}

// Computes the length of the given string (counts till it hits a null character)
size_t strlen(const char* str) 
{
	size_t len = 0;
	while (str[len])
		len++;
	return len;
}

#define VGA_WIDTH   80
#define VGA_HEIGHT  25
// The VGA Controller will read from this memory location
#define VGA_MEMORY  0xB8000 
// The y-position of the terminal cursor
size_t terminal_row;
// The x-position of the terminal cursor
size_t terminal_column;
// The color of the terminal (fg and bg)
uint8_t terminal_color;
// The buffer for the whole terminal window (interface to VGA Controller)
uint16_t* terminal_buffer = (uint16_t*)VGA_MEMORY;

// Initializes the terminal with blank characters
void terminal_initialize(void) 
{
	terminal_row = 0;
	terminal_column = 0;
	terminal_color = vga_entry_color(VGA_COLOR_GREEN, VGA_COLOR_BLUE);
	
	for (size_t y = 0; y < VGA_HEIGHT; y++) {
		for (size_t x = 0; x < VGA_WIDTH; x++) {
			const size_t index = y * VGA_WIDTH + x;
			terminal_buffer[index] = vga_entry(' ', terminal_color);
		}
	}
}

// Change the terminal color if you want to
void terminal_setcolor(uint8_t color) 
{
	terminal_color = color;
}

// Put a vga_entry with color at the given x and y position
void terminal_putentryat(char c, uint8_t color, size_t x, size_t y) 
{
	const size_t index = y * VGA_WIDTH + x;
	
	terminal_buffer[index] = vga_entry(c, color);
	
}

// Moves all the lines up by one row and clears the last line
void scroll(){
	for(int i=0;i<VGA_WIDTH*(VGA_HEIGHT-1);i++){					// Replace first line with the next line (repeat till the last line)
		terminal_buffer[i] = terminal_buffer[i+VGA_WIDTH];		
	}
	for(int i=VGA_WIDTH*(VGA_HEIGHT-1);i<VGA_WIDTH*VGA_HEIGHT;i++){ // Set the last line to blank
		terminal_buffer[i] = vga_entry(' ', terminal_color);
	}
}

// Types a character into the terminal (handles scroll, and cursor movement)
void terminal_putchar(char c) 
{
	
	terminal_putentryat(c, terminal_color, terminal_column, terminal_row);
	
	if (++terminal_column == VGA_WIDTH) {  // Increase column till its at the line's end
		terminal_column = 0;			   // Reset column
		if (++terminal_row == VGA_HEIGHT)  // Increase row till its at the max height
		{
			scroll();					   // Scroll after max height
			terminal_row--;				   // The terminal will now print in the last line
		}
	}
}

// Writes a string to the terminal
void terminal_writestring(const char* data) 
{
	for (size_t i = 0; i < strlen(data); i++)
	{
		switch(data[i]){								// We have to handle control characters ourselves
			case 0x0a:									// If the character is \n
				terminal_row++; terminal_column=0;      // Increment row, and reset column
				continue;
			case 0x1b:									// If the character is x1b
				terminal_setcolor(data[i+1]);			// Change color to the value of the next character
				i+=1;									// Skip next character
				continue;
		}
		terminal_putchar(data[i]);

	}	
}


static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}
uint8_t read_scan_code() {
    // Wait for a key press
    while ((inb(0x64) & 1) == 0); // 0x64 = status register
    return inb(0x60);		      // 0x60 = data port
}
uint8_t read_scan_code_noblock() {
    // Wait for a key press
    if((inb(0x64) & 1)==1) {
		return inb(0x60); // 0x60 = data port
	}
	else {return 0;}
}
void terminal_backspace(){
	if(terminal_column==0){																	   // If we were at a line's beginning then
		if(terminal_row==0){																   // Check if we are on the first line
			return;																			   // If yes, then don't do anything
		}
		terminal_row--;																		   // If no, then move cursor one line up
		terminal_column=VGA_WIDTH;															   // and put cursor on that line's end
		return;																				   
	}
	terminal_buffer[terminal_row*VGA_WIDTH+terminal_column-1] = vga_entry(' ',terminal_color); // Clear the character the cursor is on rn
	terminal_column--;																		   // If we aren't at a line's beginning, then move cursor to the left
}
void terminal_input_characters(){
	uint16_t startLoc = terminal_row*VGA_WIDTH+terminal_column;		// Stores the point where the input began

	char scan_code_to_ascii[128] = {						        // For translating from keyboard scancode -> ascii characters
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,   'a','s','d','f','g','h','j','k','l',';','\'','`', 0,
    '\\','z','x','c','v','b','n','m',',','.','/', 0,  '*', 0, ' '
	};
	uint8_t sc=0;													// Scan code
	char c=0;
	while(1){
		sc=read_scan_code();										// Read scan code from keyboard's IO
		if(sc==0x1c) break;											// If its the enter key, stop inputting and exit loop
		if(sc & 0x80) continue;									    // If a key was released, ignore that scan code
		if(sc==0x0e) {												// If its a backspace, then
			if(terminal_row*VGA_WIDTH+terminal_column>startLoc){	// Check if the current cursor position is beyond the starting position
				terminal_backspace();								// Call the backspace function
			}
			continue;												// Skip rendering the backspace character
		}
		c=scan_code_to_ascii[sc];									// If its a normal character scancode, convert it to ascii
		terminal_putchar(c);										// And print it in terminal
	}
	terminal_writestring("\n");


}
// The very first function called after initializing the stack in the _start function
void kernel_main(void) 
{
	/* Initialize terminal interface */
	terminal_initialize();

	terminal_writestring("(Press ENT to START) Hello World!\nWelcome to the \x1b\x14OS!");
	for(int i=0;i<=300000000;i++){
		if(i%2000==0){
			if(read_scan_code_noblock()==0x1c){
				break;
			}
		}
		if(i==100000000){
			terminal_row=0;terminal_column=0;
			terminal_setcolor(vga_entry_color(VGA_COLOR_GREEN, VGA_COLOR_BLUE));
			terminal_writestring("(Press ENT to START) Hello World!\nWelcome to the \x1b\x14OS!");
		}
		if(i==200000000){
			terminal_row=0;terminal_column=0;
			terminal_setcolor(vga_entry_color(VGA_COLOR_RED, VGA_COLOR_BLUE));
			terminal_writestring("(Press ENT to START) Hello World!\nWelcome to the \x1b\x14OS!");
		}
		if(i==300000000){
			terminal_row=0;terminal_column=0;
			terminal_setcolor(vga_entry_color(VGA_COLOR_CYAN, VGA_COLOR_BLUE));
			terminal_writestring("(Press ENT to START) Hello World!\nWelcome to the \x1b\x14OS!");
			i=0;
		}
		

	}
	terminal_setcolor(vga_entry_color(VGA_COLOR_GREEN, VGA_COLOR_BLUE));
	terminal_writestring("\nOut of the loop!\n");
	terminal_writestring("As of now, the OS can only read some basic keyboard inputs\n");
	terminal_writestring("Enter : "); 
	terminal_setcolor(vga_entry_color(VGA_COLOR_WHITE, VGA_COLOR_BLUE));
	while(1) terminal_input_characters();

}
