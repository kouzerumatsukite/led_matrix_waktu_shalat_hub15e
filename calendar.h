#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Forward declarations
int dayOfWeek(int y, int m, int d);
int daysInMonth(int y, int m);
bool isLeapYear(int y);

// Draw calendar for given year and month
void drawCalendar(int ox, int oy, int mday, int wday, int year, int month) {
  dma_display->setFont();

  // Month names for display
  const char* monthNames[12] = {
    "Januari", "Februari", "Maret", "April", "Mei", "Juni",
    "Juli", "Agustus", "September", "Oktober", "November", "Desember"
  };
  
  // Prepare header: "May 2025"
  char header[20];
  snprintf(header, sizeof(header), "%s %d", monthNames[month - 1], year);

  // Center header (each char 6 pixels wide)
  int headerX = (SCREEN_WIDTH - strlen(header) * 6) / 2;
  
  dma_display->setCursor(ox + headerX, oy);
  dma_display->setTextColor(color444(0,0,15));
  dma_display->print(monthNames[month - 1]);
  dma_display->print(" ");
  dma_display->setTextColor(color444(15,15,0));
  dma_display->print(year);

  // Weekday headers (2-letter abbreviations)
  
  const char* weekdays[] = {"Ah","Sn","Sl","Ra","Ka","Ju","Sa"};
  dma_display->setCursor(ox + 0, oy + 8);
  for (int week=0; week<7; week++){
    if(wday==week){
      dma_display->setTextColor(color444(15,15,15));
    }else{
      dma_display->setTextColor(color444(0,8,0));
    }
    dma_display->print(weekdays[week]);
    dma_display->print(" ");
  }

  // Calculate first day of month (0=Sunday)
  int firstDay = dayOfWeek(year, month, 1);

  // Number of days in month
  int dim = daysInMonth(year, month);

  int day = 1;
  int startY = 16; // Starting y position for dates

  dma_display->setTextColor(color444(8,0,8));
  for (int row = 0; row < 6; row++) {
    int x = 0;
    dma_display->setCursor(ox + x, oy + startY + row * 8);
    for (int col = 0; col < 7; col++) {
      if (row == 0 && col < firstDay) {
        dma_display->print("   "); // Empty cells before first day
      } else if (day <= dim) {
        if (day < 10) dma_display->print(' '); // Leading space for single digit
        if(day==mday){
          dma_display->setTextColor(color444(0,15,15));
        }
        else{
          dma_display->setTextColor(color444(8,0,8));
        }
        dma_display->print(day);
        dma_display->print(' ');
        day++;
      } else {
        dma_display->print("   "); // Empty cells after last day
      }
    }
  }
}

// Zeller's Congruence algorithm to find day of week
// Returns 0=Sunday, 1=Monday, ..., 6=Saturday
int dayOfWeek(int y, int m, int d) {
  if (m < 3) {
    m += 12;
    y -= 1;
  }
  int K = y % 100;
  int J = y / 100;
  int f = d + 13*(m + 1)/5 + K + K/4 + J/4 + 5*J;
  return ((f + 6) % 7); // Adjust so 0=Sunday
}

// Returns number of days in a month accounting for leap years
int daysInMonth(int y, int m) {
  if (m == 2) {
    return isLeapYear(y) ? 29 : 28;
  }
  else if (m == 4 || m == 6 || m == 9 || m == 11) {
    return 30;
  }
  else {
    return 31;
  }
}

// Leap year check
bool isLeapYear(int y) {
  return (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
}