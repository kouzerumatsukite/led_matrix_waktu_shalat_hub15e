#include "ds1307.h"
#include "matrix_device_defaults.h"
#include <time.h>
#include <WiFi.h>

struct tm_with_millis {
    struct tm tm;
    int millis;
};
/*
int64_t millis64() {
    static uint32_t lastMillis = 0;  // Last recorded value of millis()
    static uint32_t overflowCount = 0; // Number of overflows

    uint32_t currentMillis = millis();
    if (currentMillis < lastMillis) {
        // Overflow detected
        overflowCount++;
    }
    lastMillis = currentMillis;

    // Combine the overflow count and current millis to form a 64-bit value
    return (overflowCount * (uint64_t)UINT32_MAX) + currentMillis;
}*/

int64_t millis64() {
    return esp_timer_get_time() / 1000;
}

class Timekeeper {
    DS1307 rtc;
    bool time_ntp_synced = false;
    bool time_rtc_synced = false;
    bool peerClock = false;
    time_t peerSyncTime=0;
    int64_t peerSyncMillis=0;
    int64_t time_last_millis = 0;
    int64_t wifi_last_millis = 0;
    int64_t last_sync_millis = 0;
    int64_t last_sync_time = 0;
    int64_t last_ntp_now = 0;
    int64_t last_rtc_now = 0;
    int64_t last_rtc_millis = 0;
    int64_t last_ntp_millis = 0;
    int _scl;
    int _sda;
    


    public:
    Timekeeper(int sda, int scl){
        _sda = sda;
        _scl = scl;
    }

    uint8_t peerClockQuality() const { return time_ntp_synced?2:time_rtc_synced?1:0; }
    void setPeerWallTime(time_t t,unsigned ms){peerClock=true;peerSyncTime=t;peerSyncMillis=millis64()-ms;}
    int getPeerClockMillis(){return peerClock?(millis64()-peerSyncMillis)%1000:time_ntp_synced?getMillisFromInternalRTC():time_rtc_synced?getMillisFromExternalRTC():getMillisFromCPU();}
    void setUnixTimeCPU(time_t unix_time){
        last_sync_time = unix_time;
        last_sync_millis = millis64();
    }
    void setUnixTimeNTP(time_t unix_time){
        struct timeval tv;
        tv.tv_sec = unix_time;
        tv.tv_usec = 0;
        settimeofday(&tv, nullptr);
    }
    void setUnixTimeRTC(time_t unix_time){
        rtc.setUnixTime(unix_time);
    }

    void begin() {
        // Check if ntp time is already synced

        time_t now = time(nullptr);
        if (now > 1700000000) { // Roughly any date past 2023
            struct timeval tv;
            gettimeofday(&tv, nullptr);
            last_sync_time = tv.tv_sec;
            last_sync_millis = millis64() - tv.tv_usec/1000;
            time_ntp_synced = true;
            Serial.println("Synced to last NTP time");
        }else{
            // NTP time lost
            time_ntp_synced = false;
        }
        // Initialize RTC and NTP time synchronization
        if(rtc.begin(_sda, _scl)){
            Serial.println("RTC is connected!");
            // Get the current time from external RTC
            time_t rtcTime = rtc.getUnixTime();
            tm timeinfo = *localtime(&rtcTime);
            Serial.printf("RTC time: %02d:%02d:%02d %02d/%02d/%04d\n",
                timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec,
                timeinfo.tm_mday, timeinfo.tm_mon + 1, timeinfo.tm_year + 1900
            );
            // Check if external RTC time is valid (after 2023)
            if (rtcTime > 1700000000) {

                if (time_ntp_synced){
                    time_rtc_synced = true;
                    rtc.setUnixTime(now);
                    Serial.println("Internal RTC time synced to last NTP");
                }else{
                    time_rtc_synced = true;
                    last_sync_time = rtcTime;
                    last_sync_millis = millis64();

                    struct timeval tv;
                    tv.tv_sec = rtcTime;
                    tv.tv_usec = 0;
                    settimeofday(&tv, nullptr);
                    Serial.println("Synced to Internal RTC time");
                }
                time_ntp_synced = false;
                Serial.println("still needs NTP however...");
            } else {
                if (time_ntp_synced){
                    time_rtc_synced = true;
                    rtc.setUnixTime(now);
                    Serial.println("Internal RTC time synced to last NTP");
                }else{
                    Serial.println("RTC time is invalid, skipping resync.");
                }
                time_rtc_synced = false;
                Serial.println("looking for NTP time...");
            }
        }else{
            time_rtc_synced = false;
            Serial.println("RTC not connected!");
            time_rtc_synced = false;
            Serial.println("looking for NTP time...");
        }
        wifi_last_millis = millis64();
        time_last_millis = millis64();
    }

    void fallbackToRTC() {
        // Safety check: Don't sync to a missing or dead RTC
        if (!rtc.isConnected()) return;

        time_t rtc_now = rtc.getUnixTime();
        
        // Sanity check: Ensure RTC has a valid date (roughly > 2023)
        if (rtc_now > 1700000000) { 
            struct timeval tv;
            tv.tv_sec = rtc_now;
            tv.tv_usec = 0;
            settimeofday(&tv, nullptr); // <--- HARD RESET of Internal System Clock
            
            Serial.println("NTP Lease Expired. Internal System Clock re-anchored to DS1307.");
            
            peerClock=false;
            // Update tracking variables to prevent jumpiness
            last_sync_time = rtc_now;
            last_sync_millis = millis64();
        }
    }

    void sync(){
        // Check if NTP time is synced, only once every reset
        if( time_ntp_synced ){
            return;
        }
        // Check if WiFi is connected and request time from NTP server
        if ( WiFi.status() != WL_CONNECTED ) {
            if( millis64() - wifi_last_millis >= 0) {
                wifi_last_millis = millis64() + 15000;
                matrixDeviceConnectSta();
                Serial.println("Connecting WiFi to configured STA ...");
            }
            return;
        }
        // WiFi has connected, retrieve from NTP
        if ( millis64() - time_last_millis >= 0 ) {
            time_last_millis = millis64() + 8000;
            Serial.println("Requesting time from NTP server...");
            // Reset internal RTC time for evaluation
            struct timeval tv;
            tv.tv_sec = 946684800;  // Unix timestamp for 2000-01-01 00:00:00 UTC
            tv.tv_usec = 0;         // No microseconds
            settimeofday(&tv, nullptr);
            // Set timezone to GMT+8 (or your local timezone)
            // This is important for the NTP server to return the correct time
            configTime(3600*8, 0, "pool.ntp.org", "time.nist.gov", "time.google.com");
            // This function is asynchronous and will return immediately
            // The actual time will be set in the background
            return;
        }
        // Check if time is synced
        time_t now = time(nullptr);
        if (now > 1700000000) { // Roughly any date past 2023
            struct timeval tv;
            tv.tv_sec = time(nullptr);
            tv.tv_usec = 0;
            settimeofday(&tv, nullptr);
            now = time(nullptr);

            time_ntp_synced = true;
            peerClock=false;
            Serial.println("NTP time synchronized!");
    
            last_sync_time = now;
            last_sync_millis = millis64();
            Serial.println("Time is synced via WiFi.");
    
            if(rtc.isConnected()){
                // Set RTC time from NTP server
                rtc.setUnixTime(now);
                time_rtc_synced = true;
                Serial.println("RTC time set from NTP.");
            }
            // Keep STA connected for discovery, sync and Matrix Link streaming.
        }
    }

    time_t getUnixTimeFromCPU() {
        return last_sync_time + (millis64() - last_sync_millis) / 1000;
    }
    time_t getUnixTimeFromExternalRTC(){
        time_t now = rtc.getUnixTime();
        time_t now_millis = millis64();
        // For millis tracking, we need to check if the time from RTC is different from the last time
        if (now != last_rtc_now) {
            // If the time from RTC is different from the last time, update the last sync time
            if(now_millis - last_rtc_millis < 1000){
                // Recallibrate millis if the time is less than 1 second
                last_rtc_millis = now_millis;
            }else{
                // dont recallibrate millis if the time is more than 1 second
                last_rtc_millis = now_millis - (now - last_rtc_now) * 1000;
            }
            last_rtc_now = now;
        }
        return now;
    }

    time_t getUnixTimeFromInternalRTC(){
        time_t now = time(nullptr);
        time_t now_millis = millis64();
        if (now != last_ntp_now) {
            // If the time from RTC is different from the last time, update the last sync time
            if(now_millis - last_ntp_millis < 1000){
                // Recallibrate millis if the time is less than 1 second
                last_ntp_millis = now_millis;
            }else{
                // dont recallibrate millis if the time is more than 1 second
                last_ntp_millis = now_millis - (now - last_ntp_now) * 1000;
            }
            last_ntp_now = now;
        }
        return now;
    }
    int getMillisFromCPU(){
        return (millis64() - last_sync_millis) % 1000;
    }
    int getMillisFromExternalRTC(){
        return (millis64() - last_rtc_millis) % 1000;
    }
    int getMillisFromInternalRTC(){
        return (millis64() - last_ntp_millis) % 1000;
    }
    
    time_t getUnixTime() {
        // 1. Check for Lease Expiry (e.g., 1 hour)
        // 3600000 ms = 1 hour. Adjust as needed.
        if (time_ntp_synced && (millis64() - last_sync_millis > 3600000)) {
            time_ntp_synced = false; // Mark NTP as stale
            fallbackToRTC();         // Sync Internal -> External immediately
        }

        // 2. Trigger Sync (Will attempt WiFi reconnect because time_ntp_synced is now false)
        sync();

        // 3. Hierarchical Retrieval
        // Even though we just synced Internal to External, we return the 
        // External RTC time directly here as it is the current "Authority".

        if (peerClock) return peerSyncTime+(millis64()-peerSyncMillis)/1000;
        // If NTP time is synced, use it
        if (time_ntp_synced){
            return getUnixTimeFromInternalRTC();
        }
        // If RTC time is synced, use it
        if (time_rtc_synced) {
            return getUnixTimeFromExternalRTC();
        }
        // If neither is synced, return the last synced time
        // This is the time when the last sync was done
        return getUnixTimeFromCPU();
    }

    void setUnixTime(time_t unix_time){
        peerClock=false;
        setUnixTimeCPU(unix_time);
        setUnixTimeNTP(unix_time);
        setUnixTimeRTC(unix_time);
        time_ntp_synced = true;
        time_rtc_synced = true;
    }
};
