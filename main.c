#include <xc.h>
#include "main.h"

#pragma config WDTE = OFF

int operation_mode, reset_flag;
int ret, flag = 0, heat_flag = 0;

unsigned char min, sec;
char sec_arr[3], min_arr[3];

static void init_config(void) 
{
    init_clcd();
    init_matrix_keypad();
    init_timer2();

    BUZZ_DDR = 0;
    BUZZER = OFF;

    FAN_DDR = 0;
    FAN = OFF;
    
    PEIE = 1;
    GIE = 1;
}

/* main loop handles mode switching and user input */
void main(void) 
{
    unsigned char key;

    init_config();
    power_on();
    clear_dis();

    operation_mode = NOT_PRESSED;
    reset_flag = NONE_RESET;
    flag = 0;
    heat_flag = 0;

    while(1)
    {
        key = read_matrix_keypad(STATE);

        /* ignore mode selection keys when already inside a mode */
        if(operation_mode == MICRO || operation_mode == GRILL || operation_mode == CONVECTION)
        {
            // handled separately in mode_select()
        }

        /* -------- MODE SELECTION -------- */

        else if(key == 1)
        {
            flag = 0;
            heat_flag = 0;  // reset convection preheat state                
            operation_mode = MICRO;
            reset_flag = MICRO_RESET;

            clear_dis();
            clcd_print("POWER 900W", LINE2(2));
            __delay_ms(1000);
            clear_dis();
        }

        else if(key == 2)
        {
            flag = 0;
            heat_flag = 0;
            operation_mode = GRILL;
            reset_flag = GRILL_MODE_RESET;

            clear_dis();
        }

        else if(key == 3)
        {
            flag = 0;
            heat_flag = 0;  // convection restarts fresh               
            operation_mode = CONVECTION;
            reset_flag = CONVECTION_RESET;

            clear_dis();
        }

        /* -------- START / ADD TIME -------- */

        else if(key == 4)
        {
            flag = 0;

            /* quick start from menu */
            if(operation_mode == NOT_PRESSED)
            {
                min = 0;
                sec = 30;

                TMR2ON = ON;
                FAN = ON;

                operation_mode = TIME_DISPLAY;
            }
            
            /* add 30 sec if already running */
            else if(operation_mode == TIME_DISPLAY)
            {
                sec += 30;

                if(sec >= 60)
                {
                    min++;
                    sec -= 60;
                }
            }
            
            /* resume from pause */
            else if(operation_mode == PAUSE)
            {
                TMR2ON = ON;
                FAN = ON;

                operation_mode = START;
            }
        }

        else if(key == 5)
        {
            operation_mode = PAUSE;
        }

        else if(key == 6)
        {
            operation_mode = STOP;

            TMR2ON = OFF;
            FAN = OFF;

            flag = 0;     // reset time-up condition                
            heat_flag = 0;// reset convection state

            clear_dis();
        }

        /* central dispatcher */
        mode_select(key);
    }
}

/* routes execution based on current mode */
void mode_select(unsigned char key) 
{
    switch(operation_mode)
    {
        case NOT_PRESSED:
            modes_display();
            break;
            
        case START:
            
        case TIME_DISPLAY:
            time_dis();
            break;
            
        case MICRO:
            set_time(key);
            break;
            
        case GRILL:
            set_time(key);
            break;
            
        case CONVECTION:
            
            /* first phase: temperature input */
            if(heat_flag == 0) 
            {
                ret = set_temp(key);
                if(ret == FAILURE)
                {
                    flag = 1;
                    reset_flag = CONVECTION_RESET;
                }
                
                else if(ret == SUCCESS)
                {
                    TMR2ON = OFF;
                    flag = 1;
                    heat_flag = 1;   // move to next stage
                    clear_dis();
                    reset_flag = RESET_TIME;
                }
                
                else
                {
                    flag = 0;
                }
            }
            
            else    /* after preheat, allow time setting */
            {
                flag = 0;
                set_time(key);
            }
            break;
            
        case PAUSE:
            TMR2ON = OFF;
            FAN = OFF;
            break;
            
        case STOP:
            TMR2ON = OFF;
            FAN = OFF;
            operation_mode = NOT_PRESSED;
            break;
    }
    
    if(flag == 0)
        reset_flag = NONE_RESET;
    
}

/* startup animation */
void power_on(void)
{
    for(int i = 0; i < 16; i++)
    {
        clcd_putch(BLOCK, LINE1(i));
        __delay_ms(80);   
    }

    clcd_print("POWERING ON", LINE2(2));
    clcd_print("MICROWAVE OVEN", LINE3(1));

    __delay_ms(500);   

    for(int i = 15; i >= 0; i--)
    {
        clcd_putch(BLOCK, LINE4(i));
        __delay_ms(80);
    }

    __delay_ms(800);   
}

/* displays main menu */
void modes_display(void)
{
    clcd_print("1. MICRO", LINE1(0));
    clcd_print("2. GRILL", LINE2(0));
    clcd_print("3. CONVECTION", LINE3(0));
    clcd_print("4. START", LINE4(0));
    
}

void clear_dis(void) 
{
    clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
}

/* handles time input using keypad */
void set_time(unsigned char key) 
{
    static int wait, blink, blink_pos, key_count;
    
    /* reset block when entering this mode */
    if(reset_flag >= 0x11)
    {
        
        key = ALL_RELEASED;
        sec = 0;
        min = 0;
        key_count = 0;
        blink = 0;
        blink_pos = 0;
       
        clcd_print("SET TIME <MM:SS>", LINE1(0));
        clcd_print("TIME  00:00", LINE2(0));
        clcd_print("* CLEAR  # ENTER", LINE4(0));
    }

    /* digit entry logic */
    if(key != ALL_RELEASED && key != '*' && key != '#')
    {
        
        key_count++;
        
        /* first 2 digits -> seconds */
        if(key_count <= 2)
        {
            sec = sec * 10 + key;
            blink_pos = 0;
        }
        
        /* next digits -> minutes */
        else if(key_count > 2 && key_count < 5)
        {
            min = min *10 + key;
            blink_pos = 1;
        }
        
        if(key_count < 2) {
            blink_pos = 0;
        }
        
        else if(key_count >= 2 && key_count < 5) {
            blink_pos = 1;
        }
    }
    
    else if(key == '*')
    {
        /* partial clear depending on entry stage */
        if(key_count <= 2)
        {
            sec = 0;
            key_count = 0;
        }
        
        else if(key_count > 2 && key_count < 5)
        {
            min = 0;
            key_count = 2;
        }
    }
    
    else if(key == '#')
    {
        clear_dis();
        TMR2ON = 1;
        FAN = ON;
        operation_mode = TIME_DISPLAY;
    }
    
    /* convert numbers to ascii */
    sec_arr[0] = sec / 10 + '0'; 
    sec_arr[1] = sec % 10 + '0';
    sec_arr[2] = '\0';
    
    min_arr[0] = min / 10 + '0'; 
    min_arr[1] = min % 10 + '0';
    min_arr[2] = '\0';
    
    /* blinking control using software counter */
    if(wait++ == 25)
    {
        wait = 0;
        blink = !blink;
        clcd_print(min_arr, LINE2(6));
        clcd_print(sec_arr, LINE2(9));
        
    }
    
    /* blink active field */
    if(blink)
    {
        switch(blink_pos)
        {
            case 0:
                clcd_print("  ", LINE2(9));
                break;
                
            case 1:
                clcd_print("  ", LINE2(6));
                break;
        }
    }
    
        
}

/* checks door state and handles safety */
void door_status_check(void) 
{
    if(DOOR == OPEN) 
    {
        TMR2ON = OFF;
        FAN = OFF;
        BUZZER = ON;

        clcd_print("DOOR OPEN       ", LINE2(0));
        clcd_print("PLEASE CLOSE    ", LINE3(0));

        return;  
    }

    BUZZER = OFF;
    TMR2ON = ON;
    FAN = ON;
}

/* displays running time and handles countdown completion */
void time_dis(void) 
{
    /* if door open, stop everything and don't continue */
    if(DOOR == OPEN)
    {
        door_status_check();
        return;   
    }
    
    door_status_check();
    clcd_print("TIME :  ", LINE1(0));
  
    min_arr[0] = min / 10 + '0'; 
    min_arr[1] = min % 10 + '0';
    min_arr[2] = '\0';
            
    clcd_print(min_arr, LINE1(8));
    
    clcd_putch(':', LINE1(10));
        
            
    sec_arr[0] = sec / 10 + '0'; 
    sec_arr[1] = sec % 10 + '0';
    sec_arr[2] = '\0';
    
    clcd_print(sec_arr, LINE1(11));
    
    clcd_print("4. START/RESUME", LINE2(0));
    clcd_print("5. PAUSE        ", LINE3(0));
    clcd_print("6. STOP ", LINE4(0));
    
    /* time up condition - executed only once using flag */
    if((min == 0) && (sec == 0) && (flag == 0))
    {
        flag = 1;   

        TMR2ON = 0;
        FAN = OFF;

        clear_dis();
        clcd_print("TIME'S UP!", LINE2(0));
        clcd_print("ENJOY YOUR MEAL", LINE3(0));

        BUZZER = ON;
        __delay_ms(5000);
        BUZZER = OFF;

        clear_dis();
        operation_mode = NOT_PRESSED;
    }
    
    
}

/* handles convection temperature input and pre-heating */
char set_temp(unsigned char key) 
{
    
    static int wait, blink, key_count;
    static unsigned int temp;
    
    if(reset_flag == CONVECTION_RESET)
    {
        
        key = ALL_RELEASED;
        key_count = 0;
        blink = 0;
        temp = 0;
        wait = 0;
        clcd_print("SET TEMP <  C >", LINE1(0));
        clcd_putch(DEGREE, LINE1(11));
        clcd_print("TEMP :  000", LINE2(0));
        clcd_print("* CLEAR  # ENTER", LINE4(0));
    }
    
    /* build temperature digit by digit */
    if(key != ALL_RELEASED && key != '*' && key != '#')
    {
        
        key_count++;
        if(key_count <= 3)
        {
            temp = temp * 10 + key;
        }
        
    }
    
    else if(key == '*')
    {
        key_count = 0;
        temp = 0;
    }
    
    else if(key == '#')
    {
        clear_dis();
        if(temp > 180) 
        {
            clcd_print("INVALID TEMP", LINE2(2));
            BUZZER = ON;
            __delay_ms(2000);
            BUZZER = OFF;
            clear_dis();
            return FAILURE;
        }
        
        else
        {
            clcd_print("PRE HEATING", LINE1(2));
            sec = 60;   // preheat duration
            TMR2ON = ON;
            FAN = ON;
            
            clcd_print("TIME LEFT :   s",LINE3(0));
            
            /* blocking loop until preheat done */
            while(sec)
            {
                //clcd_putch((sec / 100 + '0'), LINE3(12));
                clcd_putch(((sec/10) % 10 + '0'), LINE3(12));
                clcd_putch((sec%10 + '0'), LINE3(13));   
            }
            return SUCCESS;
        }
    }
    
    /* blinking digits */
    if(wait++ == 25)
    {
        wait = 0;
        blink = !blink;
        clcd_putch((temp / 100 + '0'), LINE2(8));
        clcd_putch((((temp / 10) % 10) + '0'), LINE2(9));
        clcd_putch((temp % 10 + '0'), LINE2(10));    
    }
    
    if(blink)
    {
        clcd_print("   ", LINE2(8));
    }
    
    return MICRO_RESET;
}