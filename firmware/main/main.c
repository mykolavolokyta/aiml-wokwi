#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "driver/uart.h"
#include "room.h"
#include "hardware.h"

typedef struct {
    int ax,ay,az,adc,hz;
    bool pir,tag,light,occupied,imu_ok;
    Mode mode;
    uint32_t seq,missed,period_min,period_max;
    uint64_t sum;
    uint32_t periods;
} Sample;
static QueueHandle_t latest, control, page;
static TaskHandle_t tasks[3];
static const char *names[]={"sensorTask","cmdTask","displayTask"};
static const int stacks[]={4096,6144,4096};
static uint32_t initial_free, total_heap;
static const char *modes[]={"AUTO","ON","OFF"};

static void sample_loop(void *arg) {
    Sample s={.hz=50,.period_min=UINT32_MAX};
    Light state={0};
    TickType_t last=xTaskGetTickCount();
    int64_t prev=0;
    int edge=0;
    while(1) {
        gpio_set_level(PERIOD_PIN,edge^=1);
        int64_t now=esp_timer_get_time();
        if(prev) {
            uint32_t dt=(uint32_t)(now-prev);
            if(dt<s.period_min) s.period_min=dt;
            if(dt>s.period_max) s.period_max=dt;
            s.sum+=dt; s.periods++;
        }
        prev=now;
        Command c;
        while(xQueueReceive(control,&c,0)==pdTRUE) {
            if(c.action==SET_MODE) s.mode=c.arg;
            if(c.action==RATE) {
                s.hz=c.arg;
                s.periods=s.sum=s.period_max=0;
                s.period_min=UINT32_MAX;
            }
        }
        uint8_t a[6];
        s.imu_ok=imu_read(0x3b,a,6);
        if(s.imu_ok) {
            s.ax=(int16_t)(a[0]<<8|a[1]);
            s.ay=(int16_t)(a[2]<<8|a[3]);
            s.az=(int16_t)(a[4]<<8|a[5]);
        }
        if(adc_oneshot_read(adc,ADC_CHANNEL_3,&s.adc)!=ESP_OK) s.adc=-1;
        s.pir=gpio_get_level(PIR);
        s.tag=poll_card();
        s.light=update_light(&state,now,s.adc,s.pir||s.tag,s.mode);
        s.occupied=now<state.until;
        gpio_set_level(LAMP,s.light);
        s.seq++;
        xQueueOverwrite(latest,&s);
        if(!xTaskDelayUntil(&last,pdMS_TO_TICKS(1000/s.hz))) {
            s.missed++;
            vTaskDelay(1);
            last=xTaskGetTickCount();
        }
    }
}

static void screen_loop(void *arg) {
    lcd_start();
    bool motion=false;
    for(;;) {
        Sample s;
        char a[48],b[48];
        if(xQueuePeek(latest,&s,pdMS_TO_TICKS(100))) {
            if(motion) {
                snprintf(a,sizeof a,"X%6d Y%6d",s.ax,s.ay);
                snprintf(b,sizeof b,"Z%6d %s",s.az,s.imu_ok?"OK":"ERR");
            } else {
                snprintf(a,sizeof a,"LDR%4d P%d R%d",s.adc,s.pir,s.tag);
                snprintf(b,sizeof b,"%s %s %3dHz",modes[s.mode],s.light?"ON":"OFF",s.hz);
            }
            lcd_line(0,a); lcd_line(1,b);
        }
        xQueueReceive(page,&motion,pdMS_TO_TICKS(200));
    }
}

static void report(const Sample *s) {
    static TaskStatus_t status[24];
    uint32_t total=0;
    UBaseType_t count=uxTaskGetSystemState(status,24,&total);
    printf("uptime_ms=%lld heap_start=%lu/%lu heap_now=%lu\n",
        (long long)(esp_timer_get_time()/1000),(unsigned long)initial_free,
        (unsigned long)total_heap,(unsigned long)heap_caps_get_free_size(MALLOC_CAP_8BIT));
    printf("hz=%d n=%lu missed=%lu period_us min/avg/max=%lu/%lu/%lu\n",s->hz,
        (unsigned long)s->seq,(unsigned long)s->missed,
        (unsigned long)(s->periods?s->period_min:0),
        (unsigned long)(s->periods?s->sum/s->periods:0),(unsigned long)s->period_max);
    for(int i=0;i<3;i++) {
        unsigned spare=uxTaskGetStackHighWaterMark(tasks[i]);
        printf("%s watermark=%u/%d B (%u%%)",names[i],spare,stacks[i],100*spare/stacks[i]);
        for(unsigned j=0;j<count;j++) {
            if(status[j].xHandle==tasks[i] && total)
                printf(" runtime_us=%lu",(unsigned long)status[j].ulRunTimeCounter);
        }
        puts("");
    }
}

static void execute(char *line) {
    int64_t start=esp_timer_get_time();
    gpio_set_level(COMMAND_PIN,1);
    Command c=parse(line);
    Sample s={0};
    xQueuePeek(latest,&s,0);
    bool ok=true;
    if(c.action==SET_MODE || c.action==RATE) ok=xQueueSend(control,&c,0)==pdTRUE;
    if(c.action==ENV || c.action==MOTION) {
        bool motion=c.action==MOTION;
        xQueueOverwrite(page,&motion);
    }
    long long dispatch=esp_timer_get_time()-start;
    if(!ok) {gpio_set_level(COMMAND_PIN,0); puts("ERR busy"); return;}
    switch(c.action) {
    case HELP:
        puts("help | stats | read imu | read all | rate 10/25/50/100");
        puts("display env/imu | light auto/on/off");
        break;
    case STATS: report(&s); break;
    case ALL:
        printf("adc=%d pir=%d card=%d occupied=%d mode=%s lamp=%d rate=%d\n",
               s.adc,s.pir,s.tag,s.occupied,modes[s.mode],s.light,s.hz);
        // fall through
    case IMU:
        printf("imu_ok=%d accel_raw=%d,%d,%d\n",s.imu_ok,s.ax,s.ay,s.az);
        break;
    case INVALID: gpio_set_level(COMMAND_PIN,0); puts("ERR unknown, type help"); return;
    default: puts("queued"); break;
    }
    gpio_set_level(COMMAND_PIN,0);
    printf("OK %s dispatch_us=%lld\n",line,dispatch);
}

static void console_loop(void *arg) {
    char line[64];
    size_t n=0;
    bool overflow=false;
    for(;;) {
        uint8_t ch;
        if(uart_read_bytes(UART_NUM_0,&ch,1,portMAX_DELAY)!=1) continue;
        if(ch=='\r' || ch=='\n') {
            if(overflow) puts("ERR line too long");
            else if(n) {line[n]=0;execute(line);}
            n=0;overflow=false;
        } else if(ch==8 || ch==127) {
            if(n) n--;
        } else if(ch>=32 && ch<=126) {
            if(n<sizeof(line)-1) line[n++]=ch;
            else overflow=true;
        }
    }
}

void app_main(void) {
    setvbuf(stdout,NULL,_IONBF,0);
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_0,1024,0,0,NULL,0));
    ESP_ERROR_CHECK(uart_set_rx_timeout(UART_NUM_0,1));
    init_io();
    latest=xQueueCreate(1,sizeof(Sample));
    control=xQueueCreate(8,sizeof(Command));
    page=xQueueCreate(1,sizeof(bool));
    if(!latest || !control || !page) abort();
    TaskFunction_t loops[]={sample_loop,console_loop,screen_loop};
    for(int i=2;i>=0;i--)
        if(xTaskCreatePinnedToCore(loops[i],names[i],stacks[i],NULL,4-i,&tasks[i],1)!=pdPASS)
            abort();
    total_heap=heap_caps_get_total_size(MALLOC_CAP_8BIT);
    initial_free=heap_caps_get_free_size(MALLOC_CAP_8BIT);
    printf("RoomLight MPU=0x%02x RFID=0x%02x heap_start=%lu/%lu. Type help\n",
           imu_id,rfid_ver,(unsigned long)initial_free,(unsigned long)total_heap);
}
