# Remote Meat Thermometer — Development Journal

## Day 1 — November 10, 2026

### Objective

Define a practical sensing architecture for a remote meat thermometer and understand the electronics required to connect a food probe to an ESP32-S3.

### Progress

I began by researching Type-K thermocouple probes. These probes generate very small voltage signals, so they cannot be read directly by a microcontroller. I investigated the SparkFun MCP9600 thermocouple converter, which provides signal amplification, cold-junction compensation, and temperature data over I²C. Although this was a technically strong option, the probe and interface increased the cost and complexity of the first prototype.

I then explored NTC thermistor food probes, which are common in consumer BBQ thermometers. Their resistance decreases as temperature rises. Since an ADC measures voltage rather than resistance, the probe must form a voltage divider with a fixed resistor. The measured divider voltage can then be converted into resistance and finally temperature using a probe-specific resistance table, the Beta equation, or the Steinhart–Hart equation.

For the revised design, I selected the ESP32-S3 as the controller and investigated using an ADS1115 external ADC. The ADS1115 offers four analog input channels, 16-bit conversion, and I²C communication. A proposed single-probe signal path is:

**3.3 V → fixed resistor → measurement junction → NTC probe → GND**

The measurement junction connects to an ADS1115 analog input. As the probe heats up, its resistance decreases and the junction voltage moves toward ground. The ADS1115 digitizes this voltage and sends the reading to the ESP32-S3 over I²C.

I also studied the physical wiring needed for the prototype. I reviewed breadboard row connections, shared-ground requirements, the center isolation trench, and the ESP32-S3’s 3.3 V logic limit. For detachable probes, I found that a matching mono female jack with screw terminals can preserve the original probe plug and avoid cutting the cable. The two thermistor leads are not polarized, although identifying the jack’s tip and sleeve with a multimeter will help keep the wiring consistent.

Finally, I planned how the design could expand beyond four probes. Multiple ADS1115 modules can share the same SDA and SCL lines if each module is assigned a unique I²C address. Power, ground, and I²C can therefore be distributed across the breadboard while each probe keeps its own voltage divider and analog input.

### Key Design Decision

For the first prototype, I decided to pursue an **NTC probe + voltage divider + ADS1115 + ESP32-S3** architecture instead of the Type-K thermocouple approach. The NTC design appears more affordable and easier to scale to several cooking probes, while still allowing useful precision after calibration.

### What I Learned

- A sensor’s electrical output determines the interface circuit it needs: thermocouples produce a small voltage, while thermistors change resistance.
- An ADC does not directly measure resistance. A voltage divider converts resistance changes into a measurable voltage.
- All connected modules need a common ground so their voltage references agree.
- I²C allows several devices to share two communication lines, but devices of the same type require unique addresses.
- Mechanical details—probe diameter, connector type, cable construction, and jack access—are as important as the schematic when designing a usable cooking device.

### Open Questions and Risks

- Confirm the probe’s actual nominal resistance and temperature curve; “100 kΩ” should not be assumed without measurement or manufacturer data.
- Determine the best fixed-resistor value for the cooking temperature range rather than selecting it only from the probe’s room-temperature resistance.
- Verify the exact tip/sleeve terminal mapping of the chosen jack with a continuity test.
- Confirm how the selected ADS1115 breakout handles the ADDR pin and set each board to a documented address.
- Evaluate accuracy, response time, noise, cable effects, and safe high-temperature limits using real measurements.

### Next Steps

1. Purchase or identify the exact NTC probe and connector.
2. Measure probe resistance at room temperature and at known reference temperatures.
3. Build one voltage-divider channel on a breadboard.
4. Connect one ADS1115 to the ESP32-S3 and confirm I²C communication.
5. Record raw ADC voltage and resistance data before implementing temperature conversion and calibration.

### Reflection

The main lesson from Day 1 was that choosing a sensor is a system-level decision, not just a comparison of temperature ranges. The thermocouple solution initially looked ideal because of its professional specifications, but the NTC approach better fits the goals of an affordable, multi-probe prototype. I also moved from thinking of the probe as something that connects directly to a microcontroller to understanding the complete measurement chain: sensor, voltage divider, ADC, digital communication, and software calibration.

---

## Day 2 — November 12, 2026

### Objective

Understand the Freenove ESP32-S3-WROOM Board Lite well enough to select safe prototype pins and use its programming and debugging features deliberately.

### Progress

I studied the board pinout by separating universal microcontroller concepts from ESP32-S3-specific features. I reviewed GPIO, ADC, PWM, UART, SPI, I²C-related pin routing, touch inputs, reset, power, and ground, then investigated the board labels for camera, SD card, PSRAM, JTAG, USB, and boot strapping.

The camera and SD labels describe possible or board-specific peripheral connections rather than built-in devices on my Lite board. Because my board has no microSD slot, an SD card would require an external module. I decided that storage is unnecessary for the first sensing prototype, so those pins remain available for other purposes.

I learned that the module's PSRAM is already connected internally. GPIO35–GPIO37 participate in that memory interface and should not be wired to external devices. Application code will use PSRAM through the ESP-IDF memory APIs rather than by manually controlling those pins.

I also explored hardware debugging. The ESP32-S3 contains built-in USB JTAG, so VS Code, GDB, and OpenOCD can inspect the real processor, pause execution, set breakpoints, step through code, and examine memory. An external JTAG probe is therefore unnecessary for the first version. I will keep the external JTAG pins available while learning the built-in interface.

The board's two USB connections have different roles. The USB-UART path uses an onboard converter and UART0 for reliable flashing and serial logs. The native USB path connects directly to GPIO19 and GPIO20 and supports USB Serial/JTAG or USB-OTG functions. I plan to reserve the native USB pins so debugging remains available.

Finally, I studied the ESP32-S3 strapping pins. GPIO0, GPIO3, GPIO45, and GPIO46 are sampled during reset to select boot and hardware configuration. A circuit connected to one of these pins can accidentally change the startup mode even if the application later intends to use it as normal GPIO. I therefore chose GPIO8 for I²C SDA and GPIO9 for I²C SCL because they are available, adjacent, and do not conflict with the resources required by this prototype.

### Key Design Decisions

- Use GPIO8 for ADS1115 SDA and GPIO9 for SCL.
- Reserve GPIO19/GPIO20 for native USB.
- Avoid GPIO35–GPIO37 because they are used by the module's PSRAM.
- Avoid the ESP32-S3 strapping pins for initial sensor connections.
- Use built-in USB JTAG rather than changing eFuses or constructing an external probe.
- Omit SD-card storage from the first prototype.
- Develop the firmware with ESP-IDF and primarily C++.

### What I Learned

- A development-board pin label can describe an alternate function rather than a permanently assigned purpose.
- The ESP32-S3 GPIO matrix allows many peripheral signals to be routed to different suitable pins.
- Boot-strapping behavior must be considered before application code begins running.
- USB-UART serial communication and native USB/JTAG are separate hardware paths.
- JTAG is the hardware mechanism that allows a debugger to observe and control a real running microcontroller.
- Built-in peripherals may reserve pins even when no external wire is visible.

### Open Questions and Risks

- Confirm the physical wiring against the board and ADS1115 labels before applying power.
- Verify the ADS1115 breakout's onboard pull-up resistors and ADDR-pin arrangement.
- Confirm the probe jack's tip and sleeve terminals with a continuity test.
- Select the fixed-resistor value after measuring the real probe.
- Establish the first ESP-IDF build, flashing, logging, and JTAG-debugging workflow.

### Next Steps

1. Assemble one probe channel on the breadboard while unpowered.
2. Photograph the complete circuit and verify each connection.
3. Create the minimal ESP-IDF C++ firmware project.
4. Confirm serial logging and I²C communication before reading temperature.

### Reflection

The most important change in my understanding was that pin selection is a system-design task rather than simply finding an unused GPIO number. Each candidate pin can interact with boot configuration, memory, USB, debugging, or an onboard component. Studying these constraints took longer than copying a wiring diagram, but it made the design intentional and gave me a clearer picture of how firmware, chip architecture, and board hardware affect one another.

---

## Day 3 - November 16, 2026

### Objective

Consolidate the core C knowledge needed to work confidently with ESP-IDF, FreeRTOS, hardware drivers, and interrupt-based embedded software. Although the application will be written primarily in C++, many ESP-IDF interfaces and low-level embedded concepts follow C conventions.

### Progress

I completed a structured review of the most important C fundamentals. I revisited pass-by-value, pointers, addresses, dereferencing, and the difference between a null pointer and the value stored through a valid pointer. I also reviewed storage duration and lifetime across the stack, static storage, and the heap.

I worked through arrays and pointer decay, C strings and null terminators, structures, enumerations, unions, fixed-width integer types, and bitwise flags. Exercises confirmed my understanding of array traversal, string size versus string length, structure copying, bit masks, callback execution, and the binary and hexadecimal representation of integer data.

Memory management was a major focus. I reviewed `malloc`, `realloc`, and `free`, including ownership, use-after-free, double-free errors, and the safe pattern of storing the result of `realloc` in a temporary pointer before replacing the original pointer. This helped clarify that two pointers can refer to the same allocation and that freeing the allocation invalidates every pointer that still refers to it.

I also reviewed function pointers and callbacks, structure padding, endianness, error-code conventions, undefined behavior, and the roles of `const`, `static`, `volatile`, and `extern`. Headers, preprocessing, and state machines were already familiar, so I moved through those topics quickly and concentrated on the areas that required more careful reasoning.

The final part connected C semantics to FreeRTOS and interrupt-driven firmware. I learned that `xQueueSend(queue, &sample, ...)` receives the address of `sample` as the source location but copies `sizeof(SensorSample)` bytes into the queue's own storage. Queueing a pointer instead would copy only the address and could create a dangling-pointer problem if the original object went out of scope.

I also corrected my understanding of critical sections. They do not run at a higher priority than interrupts. Instead, they temporarily prevent eligible interrupts on the current core and use synchronization to exclude the other ESP32-S3 core. They must remain short because interrupts and the other core may be forced to wait. Blocking operations such as I�C communication, logging, Wi-Fi activity, delays, or task yielding should not occur inside a critical section or interrupt service routine.

### Connection to the Thermometer Project

The initial ADS1115 implementation will use simple periodic polling so that wiring and I�C communication can be validated with minimal complexity. A later interrupt-driven version may configure the ADS1115 `ALERT/RDY` output as a conversion-ready signal connected to an ESP32-S3 GPIO interrupt.

In that design, the interrupt service routine would perform only the minimum urgent work: notify the sensor task using an ISR-safe FreeRTOS notification. The sensor task would then perform the slower I�C read, calculate the measurement, and copy a completed `SensorSample` structure into a queue for processing or communication. This separates real-time interrupt response from normal application work.

### What I Learned

- C always passes function arguments by value, including pointer values.
- Passing an address allows a function to modify the referenced object, but the pointer itself is still copied into the function parameter.
- Object lifetime and ownership are separate from the number of pointers referring to an allocation.
- C strings require space for a terminating null character.
- Fixed-width integers and bit masks are important when working with hardware registers and protocols.
- FreeRTOS queues can copy complete structures, which avoids many shared-lifetime problems.
- Critical sections are synchronization mechanisms, not higher-priority functions.
- Interrupt handlers should do minimal work and defer slow operations to normal tasks.

### Open Questions and Risks

- Apply these concepts correctly when working with real ESP-IDF driver structures and callback APIs.
- Decide which data should be copied through queues and which resources should have a single clear owner.
- Verify which ESP-IDF APIs are safe to call from an interrupt context before implementing any ISR.
- Avoid adding concurrency before the basic sensor measurement path is proven.

### Next Steps

1. Complete and verify the unpowered breadboard wiring.
2. Create the initial ESP-IDF C++ project.
3. Use simple polling to detect and read the ADS1115.
4. Apply explicit error checking and ownership rules in the driver code.
5. Introduce FreeRTOS tasks, queues, synchronization, and interrupts only when the working prototype creates a clear need for them.

### Reflection

This review strengthened the connection between C syntax and real embedded-system behavior. I was already comfortable with several higher-level programming ideas, but C required more precise reasoning about addresses, object lifetime, memory ownership, data representation, and concurrency. Understanding these foundations should make ESP-IDF's C-based APIs less mysterious and help me write safer C++ firmware that interacts correctly with hardware and FreeRTOS.
