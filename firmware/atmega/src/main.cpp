#include "app.h"
#include <Arduino.h>

void setup() {
    app_init();
}
void loop() {
    app_loop_once();
}
