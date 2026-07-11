// class for handling button events
class Buttons
{
private:
    bool _holded[4];
    bool _pressed[4];
    bool _released[4];
    int64_t _millis[4];

    int _pin[4] = {0, 0, 0, 0}; // GPIO pins for buttons

public:
    Buttons(int, int, int, int);
    ~Buttons();
    void begin();
    void refresh();
    bool holded(int button) { return _holded[button]; }
    bool pressed(int button) { return _pressed[button]; }
    bool released(int button) { return _released[button]; }
    int pin(int button) { return _pin[button]; }
    void setPin(int button, int pin) { _pin[button] = pin; }
};

Buttons::Buttons(int pin1, int pin2, int pin3, int pin4)
{
    // Initialize button pins
    _pin[0] = pin1;
    _pin[1] = pin2;
    _pin[2] = pin3;
    _pin[3] = pin4;
}

Buttons::~Buttons()
{
}

void Buttons::begin(){
    // Set the button pins as input with pull-up resistors
    for (int i = 0; i < 4; i++)
    {
        pinMode(_pin[i], INPUT_PULLUP); 
    }
    for (int i = 0; i < 4; i++)
    {
        _holded[i] = false;
        _pressed[i] = false;
        _released[i] = false;
        _millis[i] = 0;
    }
}

void Buttons::refresh(){
    int64_t now = millis64();
    for (int i = 0; i < 4; i++)
    {
        if (digitalRead(_pin[i]) == LOW)
        {
            if (_holded[i] == false)
            {
                _pressed[i] = true;
                _millis[i] = now;
                _holded[i] = true;
            }
            else
            {
                if( now - _millis[i] > 500 )
                {
                    _pressed[i] = true;
                    _millis[i] = now - 400;
                }
                else
                {
                    _pressed[i] = false;
                }

            }
        }
        else
        {
            if (_holded[i] == true)
            {
                _released[i] = true;
            }else
            {
                _released[i] = false;
            }
            _pressed[i] = false;
            _holded[i] = false;
        }
    }
}
