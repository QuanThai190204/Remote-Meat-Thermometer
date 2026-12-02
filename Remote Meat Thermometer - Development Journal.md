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

## Day 3 — November 16, 2026

### Objective

Consolidate the core C knowledge needed to work confidently with ESP-IDF, FreeRTOS, hardware drivers, and interrupt-based embedded software. Although the application will be written primarily in C++, many ESP-IDF interfaces and low-level embedded concepts follow C conventions.

### Progress

I completed a structured review of the most important C fundamentals. I revisited pass-by-value, pointers, addresses, dereferencing, and the difference between a null pointer and the value stored through a valid pointer. I also reviewed storage duration and lifetime across the stack, static storage, and the heap.

I worked through arrays and pointer decay, C strings and null terminators, structures, enumerations, unions, fixed-width integer types, and bitwise flags. Exercises confirmed my understanding of array traversal, string size versus string length, structure copying, bit masks, callback execution, and the binary and hexadecimal representation of integer data.

Memory management was a major focus. I reviewed `malloc`, `realloc`, and `free`, including ownership, use-after-free, double-free errors, and the safe pattern of storing the result of `realloc` in a temporary pointer before replacing the original pointer. This helped clarify that two pointers can refer to the same allocation and that freeing the allocation invalidates every pointer that still refers to it.

I also reviewed function pointers and callbacks, structure padding, endianness, error-code conventions, undefined behavior, and the roles of `const`, `static`, `volatile`, and `extern`. Headers, preprocessing, and state machines were already familiar, so I moved through those topics quickly and concentrated on the areas that required more careful reasoning.

The final part connected C semantics to FreeRTOS and interrupt-driven firmware. I learned that `xQueueSend(queue, &sample, ...)` receives the address of `sample` as the source location but copies `sizeof(SensorSample)` bytes into the queue's own storage. Queueing a pointer instead would copy only the address and could create a dangling-pointer problem if the original object went out of scope.

I also corrected my understanding of critical sections. They do not run at a higher priority than interrupts. Instead, they temporarily prevent eligible interrupts on the current core and use synchronization to exclude the other ESP32-S3 core. They must remain short because interrupts and the other core may be forced to wait. Blocking operations such as I²C communication, logging, Wi-Fi activity, delays, or task yielding should not occur inside a critical section or interrupt service routine.

### Connection to the Thermometer Project

The initial ADS1115 implementation will use simple periodic polling so that wiring and I²C communication can be validated with minimal complexity. A later interrupt-driven version may configure the ADS1115 `ALERT/RDY` output as a conversion-ready signal connected to an ESP32-S3 GPIO interrupt.

In that design, the interrupt service routine would perform only the minimum urgent work: notify the sensor task using an ISR-safe FreeRTOS notification. The sensor task would then perform the slower I²C read, calculate the measurement, and copy a completed `SensorSample` structure into a queue for processing or communication. This separates real-time interrupt response from normal application work.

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

---

## Day 4 — November 18, 2026

### Objective

Begin transitioning from C fundamentals to the C++ features needed for safe ESP-IDF firmware, while resolving remaining questions about the prototype's I²C pull-ups.

### Progress

I began a structured C++ review based on the C concepts studied earlier. The first focus was the distinction between references and pointers. A reference aliases an existing object and is normally used when an object must be present, while a pointer can be null and can be redirected to another object. I also reviewed const references as a way to avoid unnecessary copies while preventing modification through the parameter. This reinforced that references improve syntax but do not remove lifetime hazards: a reference becomes invalid if the object it refers to no longer exists.

I connected constructors, destructors, and scope-based lifetime to resource management. Rather than treating cleanup as a separate manual step, C++ can bind the lifetime of a hardware or operating-system resource to an object. This RAII model is relevant to I²C devices, driver handles, locks, and dynamically allocated memory.

Ownership led into copy and move semantics. Copying a class that owns a unique hardware handle could cause two objects to believe they own the same resource, creating duplicate cleanup or conflicting access. A safer hardware wrapper should normally prohibit copying. If transfer of ownership is useful, moving can transfer the handle and leave the source object in a safe empty state. I also reviewed the intended roles of direct objects and smart pointers: use a direct member when lifetime is naturally tied to its parent, use `std::unique_ptr` when dynamic allocation or transferable ownership is actually needed, and use `std::shared_ptr` only for genuine shared ownership. `std::weak_ptr` was discussed but deprioritized because no current project requirement needs a shared-ownership graph.

The hardware discussion clarified that I²C SDA and SCL are open-drain signals and require pull-up resistors. The selected ADS1115 breakout appears to provide pull-ups for those bus lines, subject to verification on the actual board. The `ALERT/RDY` signal is a separate open-drain output and would require its own pull-up if used. It will remain unconnected in the initial polling-based prototype.

### Key Design Decisions

- Prefer scope-bound objects and RAII for firmware resources.
- Treat hardware handles as uniquely owned; do not allow owning wrappers to be copied.
- Prefer direct object composition, introducing `std::unique_ptr` only when dynamic lifetime or ownership transfer provides a clear benefit.
- Keep ADS1115 `ALERT/RDY` unconnected during the initial polling implementation.
- Verify the actual breakout's pull-up components rather than relying only on a generic module description.

### Connection to the Thermometer Project

An `Ads1115` class can eventually own or reference the I²C resource it needs and expose measurement operations without leaking low-level handle management into the application. Clear ownership rules will make initialization and cleanup easier to reason about and reduce the risk of duplicated handles or dangling references.

The pull-up clarification also separates two design stages: SDA and SCL are required for the initial polling prototype, while `ALERT/RDY` and its pull-up belong only to a later interrupt-driven revision.

### What I Learned

- References provide aliasing syntax but still depend on the referenced object's lifetime.
- Const references can avoid copies while preventing modification through the parameter.
- RAII ties resource acquisition and cleanup to object lifetime.
- Copy and move behavior must be designed deliberately for resource-owning classes.
- Smart pointers express ownership; they should not be added when a normal object already provides the correct lifetime.
- I²C bus pull-ups and the ADS1115 `ALERT/RDY` pull-up serve different signals and should not be treated as interchangeable.

### Open Questions and Risks

- Confirm the selected ADS1115 breakout's physical pull-up resistors before powering the circuit.
- Determine the exact ownership relationship between the future I²C bus wrapper and ADS1115 driver.
- Apply the reviewed copy/move rules when real ESP-IDF handles are introduced.
- No firmware classes or hardware tests were completed during this study session.

### Next Steps

1. Continue the C++ review with containers, compile-time features, callbacks, class relationships, and build organization.
2. Decide the initial ESP-IDF component boundaries.
3. Verify the unpowered breadboard wiring and the selected breakout's pull-up arrangement.
4. Create the minimal firmware project only after the hardware connections are checked.

### Reflection

The main shift was from viewing C++ features as convenience syntax to seeing them as tools for expressing lifetime and ownership. That matters in embedded software because a copied handle, dangling reference, or unclear cleanup responsibility can become a hardware-level reliability problem.

---

## Day 5 — November 19, 2026

### Objective

Complete the C++ concepts most relevant to the thermometer firmware and understand how ESP-IDF organizes C++ source files, component dependencies, and the application entry point.

### Progress

I continued the language review with strongly typed enumerations and standard containers. `enum class` prevents unintended mixing with integers or unrelated enumerations, although explicit conversion is required when a numeric representation is needed. I compared `std::array`, whose fixed-size storage is contained directly in the object, with `std::vector`, whose elements use dynamic storage. For vectors, I clarified the difference between size and capacity: size is the number of constructed elements, while capacity is the amount of allocated element storage available before reallocation. Calling `reserve` can reduce reallocations when the expected maximum is known.

I reviewed compile-time programming with `constexpr` and templates. `constexpr` can make values and functions usable during compilation when their inputs permit it, supporting fixed array sizes and `static_assert`. Template definitions generally remain visible in headers because the compiler must see their bodies when generating concrete specializations.

Callbacks connected C++ objects to C-style APIs. A lambda with no captures can convert to a compatible C function pointer. When a callback needs object state, a common C API pattern passes a `void*` context pointer that the callback converts back to the correct type. This requires careful lifetime management so the object remains valid for as long as the callback can run.

For class relationships, I distinguished inheritance from composition. Inheritance represents an "is-a" relationship and is useful when interchangeable implementations share an interface, such as real and fake sensor implementations. Composition represents a "has-a" relationship and better matches the planned design: a thermometer uses an ADS1115 and probe-conversion logic, while an ADS1115 driver uses an I²C service. A virtual base destructor is required when derived objects may be destroyed through a base pointer.

I then reviewed normal C++ project organization. Header files declare public interfaces, while `.cpp` files define implementations. `#pragma once` prevents repeated processing of the same header. Source files are normally compiled separately and then linked; including one `.cpp` file from another can produce duplicate definitions. C++ name mangling supports overloaded functions, but ESP-IDF expects the application entry symbol named `app_main`. Declaring it with `extern "C"` gives it C linkage and the expected unmangled symbol while its function body can still use C++.

Finally, I studied ESP-IDF component registration. `SRCS` lists the source files compiled for a component, and `INCLUDE_DIRS` identifies directories containing its public headers. `REQUIRES` declares dependencies that form part of the component's public interface and propagates their include paths to consumers. `PRIV_REQUIRES` declares dependencies needed only by the component's implementation. The planned structure is for the `main` component to depend on an `ads1115` component, while the ADS1115 component contains its own header and source file and privately depends on the relevant ESP-IDF driver component. This structure was studied and planned but not yet created.

I also prioritized development equipment for working at home. A multimeter is the first requirement for continuity, voltage, resistance, and pre-power checks. A basic logic analyzer is the next most useful debugging tool for I²C. A soldering station becomes necessary before permanent assembly, or sooner if module headers are not installed. An oscilloscope is valuable later for signal integrity and analog-noise investigation but is not required for the first prototype. I will begin development on Windows and consider Linux or WSL later if the toolchain creates a practical reason to switch.

### Key Design Decisions

- Prefer composition for the planned `Thermometer`, `Ads1115`, probe-conversion, and I²C relationships.
- Use inheritance only when a real interface-substitution requirement appears, such as swapping real and fake sensor implementations for testing.
- Keep resource-owning hardware wrappers non-copyable; add move support only if ownership transfer is useful.
- Plan separate `main` and `ads1115` ESP-IDF components with public and private dependencies declared deliberately.
- Keep `app_main` as the C-linkage entry point while implementing the firmware in C++.
- Prioritize a multimeter, then a logic analyzer; defer an oscilloscope until measurements justify it.

### Connection to the Thermometer Project

These concepts provide a concrete direction for the first firmware structure. The application component can coordinate the prototype, while an ADS1115 component isolates register access and I²C transactions. Composition and explicit ownership should keep the measurement path understandable, and clear component dependencies should prevent low-level driver details from spreading into higher layers.

The container review also highlighted that dynamic allocation should be intentional in embedded code. The first fixed set of sensor channels may be represented with fixed-size objects or `std::array`; a `std::vector` should be used only if a genuinely variable collection is needed.

### What I Learned

- Strong types such as `enum class` prevent accidental conversions.
- `std::array` has a fixed size, while a vector's capacity can exceed its current size and grow through reallocation.
- Template definitions normally need to be visible where the compiler instantiates them.
- Noncapturing lambdas can satisfy C callback signatures; stateful callbacks require an explicit context and valid lifetime.
- Header files expose declarations, source files provide definitions, and the linker combines separately compiled translation units.
- `extern "C"` changes linkage and symbol naming, not the language used inside the function body.
- ESP-IDF component dependencies control both linking and header visibility.

### Open Questions and Risks

- Confirm the exact ESP-IDF component names required by the ADS1115 implementation when the selected ESP-IDF version is installed.
- Decide whether the I²C abstraction should be a direct member, reference, or uniquely owned object after the first driver design is sketched.
- Avoid dynamic allocation where a fixed-size structure is sufficient.
- Ensure callback context objects outlive every registered callback.
- No ESP-IDF project, ADS1115 driver, I²C transaction, or ADC measurement was implemented or tested during these sessions.

### Next Steps

1. Verify the breadboard connections with a multimeter before applying power.
2. Create the initial ESP-IDF C++ project.
3. Add the planned `main` and `ads1115` components and their CMake registration.
4. Initialize I²C on GPIO8/GPIO9 and probe address `0x48`.
5. Read raw ADS1115 values before adding voltage, resistance, or temperature conversion.
6. Add abstractions only when the working measurement path demonstrates a clear need.

### Reflection

The two-day review connected language rules to actual firmware architecture. C++ now feels less like an additional layer over C and more like a way to make ownership, lifetime, interfaces, and dependencies explicit. The next challenge is to keep the first implementation small enough that these tools improve clarity rather than adding abstraction before the hardware path works.

---

## Day 6 — November 20, 2026

### Objective

Move from C++ and ESP-IDF theory into the first working firmware skeleton: create the project structure, build and run it on the ESP32-S3, initialize the I²C master, and begin an ADS1115 driver component without claiming unperformed hardware tests.

### Progress

I created the first ESP-IDF C++ project using ESP-IDF v6.1.1. The application source was changed to `main/main.cpp`, with root and component `CMakeLists.txt` files defining the build. The C++ application exposes `app_main` with C linkage so ESP-IDF can locate the expected entry symbol while the implementation remains C++.

I completed the basic development cycle by building the project, flashing it to the ESP32-S3, and opening the serial monitor. The board booted successfully and printed the application log `MAIN: Remote Meat Thermometer firmware started`. The boot output identified an ESP32-S3 revision v0.2. It also reported that 16 MB of flash was detected while the binary was configured for 2 MB. The firmware still ran, but the configuration mismatch remains to be corrected rather than ignored.

I then initialized the new ESP-IDF I²C master driver using `driver/i2c_master.h`. The application creates a master bus with `i2c_new_master_bus()`, using GPIO8 for SDA and GPIO9 for SCL, and later releases it with `i2c_del_master_bus()`. The serial output confirmed that the I²C master initialization path executed successfully.

I created a separate ADS1115 component with the planned structure:

- `components/ads1115/CMakeLists.txt`
- `components/ads1115/include/ads1115.hpp`
- `components/ads1115/ads1115.cpp`

The `Ads1115` class accepts an `i2c_master_bus_handle_t` during initialization. It prepares an `i2c_device_config_t` using seven-bit addressing, address `0x48`, and a 100 kHz SCL speed, then registers the device configuration with `i2c_master_bus_add_device()`. The class uses RAII for the device handle: its destructor calls `i2c_master_bus_rm_device()` when a handle exists, and copy construction and copy assignment are disabled to prevent duplicate ownership.

I also clarified the ESP-IDF component dependencies. The ADS1115 component uses `REQUIRES esp_driver_i2c` because its public header exposes ESP-IDF I²C types. The `main` component still directly includes `driver/i2c_master.h` and calls the bus-management APIs, so it should declare its own private dependency on `esp_driver_i2c` in addition to `ads1115`. Relying on a transitive dependency might compile but would hide a real direct dependency.

Registering an I²C device handle only configures the software driver; it does not prove that a physical ADS1115 is connected or responding. The hardware was not yet wired, so no I²C acknowledgment, register read, ADC conversion, voltage measurement, or temperature calculation was completed today.

### Key Design Decisions

- Use ESP-IDF v6.1.1 and implement the application in C++.
- Keep `main` and `ads1115` as separate ESP-IDF components.
- Use GPIO8 for SDA, GPIO9 for SCL, a 100 kHz bus speed, and ADS1115 address `0x48` for the initial prototype.
- Manage the ADS1115 device handle through a non-copyable RAII class.
- Declare direct component dependencies explicitly instead of depending on transitive header visibility.
- Validate the sensor with a real I²C probe before adding conversion or temperature logic.

### Connection to the Thermometer Project

The project now has the first executable firmware path and the beginning of the intended driver boundary. `main` owns the I²C bus lifecycle, while the ADS1115 component owns its registered device handle. This applies the ownership, RAII, header/source separation, and component-dependency concepts studied during the previous two days.

The successful build, flash, monitor, and I²C initialization establish the software foundation for the first physical sensor test. They do not yet validate the ADS1115, probe circuit, or temperature-measurement chain.

### What I Learned

- Building, flashing, and monitoring are separate stages, and a normal reset prints the bootloader and application logs again.
- `app_main` needs the symbol name expected by ESP-IDF even when its body is written in C++.
- `i2c_new_master_bus()` initializes the controller and bus resources; it does not detect a sensor by itself.
- `i2c_master_bus_add_device()` registers device configuration with the driver but does not establish that the physical device acknowledged communication.
- RAII can safely connect an ESP-IDF handle's cleanup to a C++ object's lifetime.
- A component that directly uses an API should declare the corresponding dependency even if another component also exposes it transitively.

### Open Questions and Risks

- Correct the flash-size configuration so it matches the detected 16 MB device.
- Verify the ADS1115 breakout wiring and pull-ups before applying power.
- Confirm that address `0x48` acknowledges after the hardware is connected.
- Check every ESP-IDF return code and keep cleanup order correct: remove the ADS1115 device before deleting the I²C bus.
- No physical ADS1115 communication or analog measurement has been demonstrated yet.

### Next Steps

1. Resolve the configured 2 MB versus detected 16 MB flash-size mismatch.
2. Verify the unpowered ADS1115 wiring with a multimeter.
3. Connect the ADS1115 to 3.3 V, GND, GPIO8/SDA, and GPIO9/SCL, with `ADDR` configured for `0x48`.
4. Implement and run an I²C `probe()` operation that checks for an acknowledgment from `0x48`.
5. After communication is confirmed, read an ADS1115 register and then obtain raw ADC conversion values.
6. Delay voltage, resistance, calibration, and temperature conversion until the raw measurement path works.

### Reflection

Today was the first point where the project moved from researching and planning into firmware that ran on the actual ESP32-S3. The most useful lesson was that successful software configuration is not the same as successful hardware communication. Keeping that distinction explicit should make the next debugging stage more disciplined: verify the bus, then the device acknowledgment, then register access, and only afterward the analog and temperature calculations.

---

## Day 7 — November 23, 2026

### Objective

Validate the first physical I²C connection between the ESP32-S3 and ADS1115, then inspect the bus transaction with a logic analyzer to connect the firmware result to the electrical protocol.

### Progress

I completed the initial ADS1115 wiring:

- ESP32-S3 GPIO8 → ADS1115 SDA
- ESP32-S3 GPIO9 → ADS1115 SCL
- ESP32-S3 3.3 V → ADS1115 VDD
- ESP32-S3 GND → ADS1115 GND
- ADS1115 ADDR → GND, selecting address `0x48`

I added `Ads1115::probe(int timeout_ms) const`. The method validates that the I²C bus handle exists, rejects a negative timeout, and calls `i2c_master_probe(bus_handle_, address_, timeout_ms)`. The application handles the result explicitly: `ESP_OK` reports detection, `ESP_ERR_NOT_FOUND` reports no acknowledgment, and other failures are logged using `esp_err_to_name()`.

Running the firmware successfully detected the ADS1115 at `0x48`. This was the first verified communication with the physical ADC. It confirmed that the device was powered, the SDA/SCL wiring and shared ground were functional, the bus had working pull-ups, ADDR selected the expected address, and the ADS1115 acknowledged the transaction. It did not yet verify register access or analog conversion.

I then captured the probe transaction with a logic analyzer. The waveform showed the expected I²C structure: a START condition, eight transmitted address/R/W bits, a ninth clock for acknowledgment, and a STOP condition. The capture was consistent with the ADS1115 pulling SDA low during the acknowledgment bit.

The timing analysis estimated approximately 22 µs across two SCL periods, or about 11 µs per period. This corresponds to roughly 91 kHz, reasonably close to the configured 100 kHz bus rate. I also measured approximately 4 µs between the SDA transition and the relevant SCL sampling edge, providing a clear stable-data interval in this capture.

The address representation initially caused confusion. ADS1115 address `0x48` is the seven-bit value `1001000`. I²C places that address in bits 7–1 of the first transmitted byte and uses bit 0 for the read/write direction. Therefore, the transmitted address byte is `0x90` (`10010000`) for a write and `0x91` (`10010001`) for a read. Seeing `0x90` on the wire is therefore consistent with probing the seven-bit device address `0x48`.

I also clarified the timing rules visible in the capture. A START condition is SDA changing from HIGH to LOW while SCL is HIGH, and a STOP condition is SDA changing from LOW to HIGH while SCL is HIGH. Ordinary data should change while SCL is LOW and remain stable while SCL is HIGH. The receiver interprets SDA after the SCL rising transition, during the stable HIGH interval, rather than treating an arbitrary voltage on the rising slope as the bit value. I also reviewed the time units used by the analyzer: one microsecond (µs) is 1,000 nanoseconds (ns).

### Key Design Decisions

- Keep the initial ADS1115 address at `0x48` by tying ADDR to GND.
- Continue using GPIO8/GPIO9 and the 100 kHz standard-mode I²C configuration.
- Preserve explicit probe result handling rather than treating every failure as “device not found.”
- Use the logic analyzer to validate bus-level behavior before moving to register configuration and ADC conversions.
- Using osciloscope and figure out that there is a noise that raises SDA from 0 to 2.5V before SCL raises to HIGH, which alters bit value. Figuring out the noise is from the motor nearby, once the motor is removed, the noise is gone and I can correctly read the value. (first fix using osciloscope)  

### Connection to the Thermometer Project

The digital communication path from the ESP32-S3 to the ADS1115 is now physically verified. This completes the earlier milestone of proving power, wiring, I²C initialization, addressing, and device acknowledgment. The remaining measurement chain—ADS1115 configuration, analog input sampling, probe resistance calculation, and temperature conversion—has not yet been validated.

The logic-analyzer capture also provides evidence beyond a successful log message. It shows the clock, transmitted address byte, and acknowledgment on the actual wires, which will be useful when debugging future register transactions.

### What I Learned

- An ESP-IDF probe result of `ESP_OK` means a device acknowledged the selected address.
- A seven-bit I²C address is shifted left before transmission so the lowest bit can carry the read/write direction.
- `0x48`, `0x90`, and `0x91` describe the same device in different address/transaction contexts.
- Each address transfer uses eight data bits followed by a ninth acknowledgment clock.
- SDA is expected to remain stable during the SCL HIGH interval except for START and STOP conditions.
- Logic-analyzer timing measurements can confirm whether the observed bus frequency is consistent with the firmware configuration.

### Open Questions and Risks

- The ADS1115 configuration register has not yet been written or read back.
- No conversion-ready status, raw ADC sample, input voltage, thermistor resistance, or temperature has been measured.
- The earlier flash-size configuration mismatch still needs to be resolved if it remains present.
- Future captures should record analyzer settings such as sample rate and decoder configuration so measurements are reproducible.

### Next Steps

1. Implement an ADS1115 register-write operation.
2. Configure the multiplexer, programmable gain, operating mode, data rate, and comparator bits deliberately.
3. Read back the configuration register to verify the transaction.
4. Capture and decode the register transaction with the logic analyzer.
5. Read a raw conversion value only after configuration access works.
6. Add the probe voltage divider and temperature-conversion stages afterward.

### Reflection

Today connected three levels of the project that had previously been separate: C++ driver code, the ESP-IDF I²C API, and the electrical waveform on the wires. A successful address probe was useful, but observing the address byte and acknowledgment made the result much more concrete. I now have a clearer model of how the seven-bit address, read/write bit, clock edges, data stability, and acknowledgment combine into a real I²C transaction.

---

## Day 8 — November 24, 2026

### Objective

Understand the ADS1115 configuration register well enough to choose safe initial settings, implement the first register-write path in the C++ driver, and relate the transmitted bytes to the I²C waveform.

### Progress

I first researched the electrical limits and conversion behavior that must guide the software configuration. With the ADS1115 powered from 3.3 V, an analog input must remain between approximately −0.3 V and 3.6 V as an absolute stress limit. The programmable-gain setting changes the converter's full-scale measurement range but does not permit the physical input to exceed the supply-related limits.

For the initial single-ended AIN0-to-GND measurement, I selected the ±4.096 V PGA range because it covers the intended 0–3.3 V signal. In single-ended mode, the useful positive output spans codes 0 through 32,767. A smaller PGA range would provide finer voltage resolution, but only when the signal is guaranteed to remain within that range; the ADS1115 does not automatically select the range.

I selected single-shot operation at 8 samples per second and disabled the comparator. The low data rate prioritizes noise stability for the first measurement tests rather than conversion speed. I also reinforced that resolution is not the same as accuracy, and that the actual divider supply voltage must eventually be included in the thermistor-resistance calculation.

I expanded the ADS1115 C++ interface with strongly typed settings for the input multiplexer, PGA range, operating mode, data rate, and comparator queue. The public interface declares configuration-building and conversion-start operations, while the private register enumeration identifies the conversion (`0x00`), configuration (`0x01`), low-threshold (`0x02`), and high-threshold (`0x03`) registers. The method implementations remain in the `.cpp` file; the header contains the interface, enum definitions, constants, and declarations required by callers.

The selected configuration produces the 16-bit word `0xC303`, or `1100 0011 0000 0011` in binary:

- OS = `1`: start a single conversion
- MUX = `100`: measure AIN0 relative to GND
- PGA = `001`: ±4.096 V full-scale range
- MODE = `1`: single-shot mode
- DR = `000`: 8 samples per second
- COMP_MODE = `0`: traditional comparator
- COMP_POL = `0`: active-low
- COMP_LAT = `0`: non-latching
- COMP_QUE = `11`: comparator disabled

I implemented a register-write helper that sends the register pointer followed by the 16-bit value in most-significant-byte-first order. Writing the initial configuration therefore transmits the three-byte payload `0x01, 0xC3, 0x03` through `i2c_master_transmit()` with the existing 100 ms timeout. The single-conversion method builds the selected word and writes it to the configuration register. I added and reviewed the code manually, then confirmed that the write path runs successfully.

I also corrected my count of the clock pulses visible during the write. I²C transfers data in eight-bit bytes, and each byte is followed by a ninth ACK/NACK clock. The configuration write contains four byte frames on the wire: the slave address/write byte, register pointer, configuration MSB, and configuration LSB. It therefore uses 36 SCL pulses, not 29. If a separate address probe occurs immediately beforehand, that adds another nine pulses for a total of 45. START and STOP are SDA transitions and do not add clock pulses.

On the oscilloscope, I observed SDA rising only partway to approximately 1.75 V immediately after several ACK/NACK bits, except around the address phase. The reason has not yet been established, so I recorded it as a signal-integrity observation rather than assuming it is normal behavior.

### Key Design Decisions

- Use AIN0-to-GND, ±4.096 V PGA, single-shot operation, 8 SPS, and comparator-disabled mode for the first conversion tests.
- Build configuration words from typed settings instead of scattering unexplained hexadecimal constants through the driver.
- Keep register serialization inside a private helper that sends the pointer, MSB, and LSB in the ADS1115-required order.
- Verify the configuration by reading it back before trusting conversion results.
- Treat the partial SDA rise as unresolved until it is reproduced and measured more carefully.

### Connection to the Thermometer Project

This is the first step beyond detecting the ADS1115 address. The driver can now request a deliberate conversion configuration for the analog channel that will later receive the probe voltage-divider signal. Typed configuration fields make the electrical choices visible in the code and reduce the risk of changing unrelated register bits accidentally.

The completed transmit confirms the register-write path, but it does not confirm that the conversion finished or that the analog result is correct. Those require configuration readback, conversion-ready checking, and a conversion-register read.

### What I Learned

- PGA selection controls digital full-scale range and resolution; it does not protect the ADC from excessive input voltage.
- ADS1115 16-bit registers are addressed through an eight-bit pointer and transmitted most-significant byte first.
- A successful `i2c_master_transmit()` means the write transaction completed, not that a single-shot conversion has finished.
- Every transferred byte has eight data clocks followed by an ACK/NACK clock.
- A configuration write of address plus three payload bytes produces 36 SCL pulses.
- Header files expose the interface and required types, while the `.cpp` file contains the non-template method implementations.

### Open Questions and Risks

- Read the configuration register back and confirm it contains `0xC303`.
- Determine how the driver will check the OS bit or otherwise wait for the 8 SPS single-shot conversion to complete.
- Read the conversion register and validate the signed raw value.
- Investigate the approximately 1.75 V partial SDA rise after ACK/NACK using repeatable captures and documented analyzer settings.
- Check whether pull-up strength, bus capacitance, probe grounding, nearby interference, or measurement setup contributes to the waveform before drawing a conclusion.
- No ADC voltage, thermistor resistance, calibration result, or temperature measurement was completed today.
- The finalized register code still needs to be committed to the project repository after review.

### Next Steps

1. Implement a 16-bit register-read helper.
2. Read back the configuration register and compare it with `0xC303`.
3. Poll or check the OS bit until the single-shot conversion is ready.
4. Read the conversion register and log the raw signed ADC code.
5. Convert the raw code to voltage using the selected PGA range.
6. Re-capture the complete write/read sequence and investigate the abnormal SDA level.
7. Commit the reviewed driver changes before beginning thermistor conversion.

### Reflection

Today changed the ADS1115 from a device that merely acknowledged its address into a device I could configure intentionally. The most valuable part was connecting the datasheet's register table to C++ types, the exact bytes sent over I²C, and the clock pulses visible on the oscilloscope. I also learned to separate a successful write from a verified conversion: the next stage must prove the stored configuration and returned ADC value rather than assuming they are correct.

---

## Day 9 — November 25, 2026

### Objective

Complete a reusable ADS1115 voltage-acquisition path, run it periodically with FreeRTOS timing, and begin separating NTC thermistor calculations into their own firmware component.

### Progress

I extended the ADS1115 driver from register configuration to a complete single-shot conversion path. The driver can now read 16-bit registers, inspect the configuration register's OS bit to determine when a conversion is ready, read the signed conversion code, and convert that code to volts using the selected PGA range. The higher-level `read_voltage()` operation accepts the multiplexer, PGA range, and data rate as parameters, starts the conversion, polls readiness, and returns `ESP_ERR_TIMEOUT` if the device does not become ready within 20 checks separated by 10 ms.

I tested the path using AIN0-to-GND, the ±4.096 V range, and 8 samples per second. One test returned raw code `7401`, which converted to approximately `0.925125 V` using the 125 µV-per-code scale for that range. Connecting AIN0 to ground also produced the expected near-ground behavior. These checks verified the conversion-ready, signed-register-read, and raw-to-voltage path rather than only confirming that the device acknowledged on I²C.

I then added `read_average_voltage()`. It rejects a sample count of zero, performs sequential voltage conversions, and returns their arithmetic mean. The application currently averages eight samples. At 8 SPS, collecting eight new single-shot samples takes roughly one second, so the measurement interval must allow time for the acquisition itself.

The application now repeats this averaged measurement on a two-second period using `xTaskDelayUntil()`. I clarified that this function maintains an absolute periodic schedule: the stored wake time advances by the configured period, producing target times such as 2, 4, 6, and 8 seconds from the starting reference. This differs from delaying for two seconds after the measurement finishes, which would add acquisition time to every cycle and cause drift.

Finally, I created the local component structure `components/ntc_thermistor/`, containing `include/ntc_thermistor.hpp`, `ntc_thermistor.cpp`, and `CMakeLists.txt`. Its initial API stores the divider supply voltage and fixed resistance, then converts a measured junction voltage using:

`R_NTC = R_fixed × V_measured / (V_supply − V_measured)`

The implementation validates its configuration and rejects non-finite voltages, negative voltages, and voltages greater than or equal to the supply. I used a provisional `10 kΩ` fixed resistor and `3.404125 V` supply value while organizing the code. The supply value came from the ADS1115 reading with AIN0 connected to VDD and still requires confirmation with a multimeter.

### Key Design Decisions

- Keep the ADC conversion API parameterized so channel, PGA range, and data rate remain explicit at each call site.
- Average eight independent single-shot samples before reporting a voltage.
- Use `xTaskDelayUntil()` for a stable two-second acquisition period rather than delaying relative to the end of each loop.
- Separate thermistor-divider calculations from the ADS1115 driver so the ADC component remains responsible only for data acquisition.
- Treat `3.404125 V` and `10 kΩ` as provisional engineering inputs, not calibrated values.

### Connection to the Thermometer Project

The firmware now covers the path from an analog voltage at AIN0 to a periodically reported averaged voltage. This completes the ADC acquisition stage needed before a real NTC divider can be interpreted. The new thermistor component establishes the next boundary in the design: the ADS1115 produces voltage, while the thermistor logic converts that voltage into resistance. Temperature conversion will remain a later stage because it requires the actual probe and a verified resistance curve.

### What I Learned

- A complete single-shot ADC operation requires configuration, conversion-ready checking, signed data retrieval, and scale conversion.
- The PGA selection must be passed consistently into both configuration and raw-code conversion.
- Averaging reduces short-term variation but increases acquisition time in proportion to the sample count and data rate.
- `xTaskDelayUntil()` maintains a periodic schedule by updating the previous wake time; it does not run concurrently with the measurement code.
- Divider resistance calculations require the actual supply voltage, even when that value is stored as a class configuration rather than passed into every method call.
- Separating acquisition and sensor-model components creates clearer responsibilities and makes later testing easier.

### Open Questions and Risks

- The `3.404125 V` supply estimate is derived from the ADC and must be checked with a multimeter before it is treated as the divider supply voltage.
- The actual fixed resistor must be measured rather than assumed to be exactly `10 kΩ`.
- I do not yet have the selected NTC probe available, so no real thermistor resistance or temperature measurement has been completed.
- The probe's resistance-versus-temperature behavior and final conversion model remain unverified.
- The local `ntc_thermistor` component still needs review and a source-code commit to the repository.

### Next Steps

1. Measure the divider supply and fixed resistor with a multimeter.
2. Obtain and wire the NTC probe as a voltage divider connected to ADS1115 AIN0.
3. Test the voltage-to-resistance calculation with real measurements and boundary cases.
4. Commit the reviewed `ntc_thermistor` component and integrate it into the measurement loop.
5. Characterize the probe before choosing and validating a resistance-to-temperature model.

### Reflection

Today moved the firmware from individual ADS1115 register operations to a repeatable measurement pipeline. The most useful change in my understanding was seeing how data rate, averaging, and task timing interact: a measurement period is a scheduling decision that must account for the time required to collect the samples. Separating voltage acquisition from thermistor calculations also made the path toward temperature measurement clearer without claiming results that the unavailable probe cannot yet provide.

---

## Day 10 — November 26, 2026

### Objective

Define a defensible method for characterizing the actual food probe before implementing temperature conversion, and begin studying the FreeRTOS concepts that will later structure the thermometer firmware.

### Progress

I identified the probe currently available to me as the probe supplied with a ThermoPro TP16 thermometer. eBasic sells a compatible replacement, but the available product information did not provide the electrical data required by the firmware: nominal resistance at 25°C, Beta value, Steinhart–Hart coefficients, resistance table, or tolerance. The listings describe an NTC probe and provide an approximate operating range and product-level accuracy claim, but those values are not enough to calculate temperature from resistance. I therefore cannot safely assume that this probe is a standard 10 kΩ or 100 kΩ thermistor.

I reviewed how to measure the isolated probe directly with a multimeter. In resistance mode, the meter applies a small internal test stimulus, measures the response, and calculates resistance using Ohm's law. The probe must be disconnected from the powered circuit; one meter lead connects to each probe wire. Because the thermistor is not polarized, swapping the red and black meter leads does not change the resistance result.

I then developed a calibration approach using a stirred water bath with the probe and a trusted reference thermometer positioned close together but away from the container walls and bottom. An ice-water bath can remain close to 0°C while sufficient ice is still present and the mixture is stirred. For warmer water that is cooling, temperature and resistance must be recorded as synchronized pairs. Averaging several resistance readings is appropriate only when the bath temperature is stable; otherwise sensor response lag can pair a resistance value with the wrong reference temperature.

Three accurate temperature-resistance pairs are mathematically sufficient to solve the three Steinhart–Hart coefficients exactly. However, an exact three-point solution is sensitive to measurement error. With more than three points, the system becomes overdetermined and the coefficients can be fitted by least squares to reduce total error. A practical first plan is seven to ten well-spaced stable temperatures across the intended range—for example 0, 20, 35, 50, 65, 80, and 95°C—with three to five repeated readings at each point. One hundred distinct pairs could improve the fit if every pair is accurate and well distributed, but it is usually less useful than a smaller, carefully controlled dataset.

While the thermometer work is waiting for measurement equipment and probe characterization, I began a structured FreeRTOS review using the separate `QuanThai190204/ESP32` repository as a learning sandbox. The planned sequence covers tasks and scheduling, delays, priorities, queues, synchronization, task notifications, event groups, timers, interrupts, reliability, multicore behavior, power management, and finally the thermometer's task architecture.

I completed the first topic on the scheduler and task states. I distinguished Running, Ready, Blocked, and Suspended tasks and corrected the transition after a delay expires: a task moves from Blocked to Ready, then runs only if the scheduler selects it. I also confirmed that a continuously running high-priority task that never blocks or yields can starve lower-priority tasks. The next topic—task creation and lifetime—was introduced, but I have not yet completed its exercises or added new FreeRTOS experiment code.

### Key Design Decisions

- Characterize the actual ThermoPro TP16 probe rather than assuming a generic thermistor specification.
- Fit Steinhart–Hart coefficients from more than three calibration points using regression instead of relying on an exact three-point solution.
- Begin with seven to ten well-spaced stable temperatures and repeated measurements at each point.
- Record synchronized reference-temperature and resistance pairs whenever the bath temperature is changing.
- Use the separate `ESP32` repository for focused FreeRTOS experiments before transferring proven patterns into the thermometer firmware.

### Connection to the Thermometer Project

Probe characterization is now the main prerequisite for the resistance-to-temperature stage. The existing ADS1115 path can measure divider voltage, but accurate temperature conversion still depends on independently measured probe behavior, the actual fixed-resistor value, and the divider supply voltage.

The FreeRTOS study supports the later software architecture. A sensor task will need to block between acquisition periods so other tasks can run, and its priority must be chosen without starving display, communication, alarm, or logging work. The learning repository provides a safe place to test those behaviors without destabilizing the working ADC code.

### What I Learned

- Product temperature range and accuracy claims do not replace the thermistor's electrical resistance model.
- A multimeter measures resistance by applying a known internal stimulus and using the measured electrical response.
- Calibration data must pair resistance with the reference temperature at the same moment.
- Three points can solve three Steinhart–Hart coefficients, but additional accurate points allow a more robust least-squares fit.
- Calibration-point quality, stability, and distribution matter more than collecting a large number of uncontrolled readings.
- In FreeRTOS, Ready means eligible to run, not currently executing.
- A delay moves a task to Blocked; expiry returns it to Ready.
- Priority does not create processor time for lower-priority tasks if a higher-priority task never blocks or yields.

### Open Questions and Risks

- The TP16-compatible probe's nominal resistance, tolerance, and resistance curve remain unknown.
- No resistance or calibration-bath measurements were performed today.
- The accuracy and calibration status of the reference thermometer must be considered.
- Probe and reference-sensor response times may differ, especially while water is cooling.
- The final calibration temperature range should reflect actual cooking use rather than only the convenient 0–100°C water range.
- FreeRTOS task-creation and lifetime exercises are still incomplete, and no scheduler experiment has yet been committed.

### Next Steps

1. Measure the disconnected probe at room temperature with a multimeter.
2. Verify the divider supply voltage and actual fixed-resistor resistance.
3. Prepare a stirred-bath procedure and record stable, synchronized temperature-resistance pairs.
4. Fit Steinhart–Hart coefficients by least squares and validate them against measurements not used for fitting.
5. Continue the FreeRTOS task-creation lesson in the `ESP32` repository, then test delays and scheduling behavior on the ESP32-S3.
6. Transfer only verified FreeRTOS patterns into the thermometer firmware when the task architecture requires them.

### Reflection

Today clarified that the missing probe datasheet is not a dead end, but it changes the work from looking up constants to designing a careful characterization experiment. I also saw a connection between measurement quality and software design: both require controlling timing and state instead of assuming that values observed at different moments belong together. Beginning FreeRTOS with task states gave me a stronger foundation for deciding how future sensor and communication tasks should share the processor.

---

## Day 11 — November 30, 2026

### Objective

Collect real resistance-versus-temperature data for the ThermoPro TP16 probe, produce a preliminary Steinhart–Hart model, choose a divider resistor suited to the main cooking range, and continue the FreeRTOS study needed for the eventual multitask firmware architecture.

### Progress

#### Probe measurement and model fitting

I measured the disconnected probe at approximately 21–22°C and obtained `116.3 kΩ`. This is consistent with, but does not prove, a nominal 100 kΩ NTC thermistor at 25°C. The result does not establish the probe's Beta value, tolerance, or original thermometer circuit.

I then collected and reviewed 50 temperature-resistance pairs spanning `35.8–197.8°F` (`2.1–92.1°C`). Two transcription checks were resolved: `64.9°F → 140.6 kΩ` was confirmed, and `193.5°F → 9.26 kΩ` was corrected and confirmed. One pair, `135.3°F → 29.12 kΩ`, was flagged as inconsistent because its resistance was higher than the nearby `134.4°F → 28.52 kΩ` measurement even though an NTC thermistor's resistance should decrease as temperature rises.

The data was fitted to the three-coefficient Steinhart–Hart equation:

`1 / T = A + B ln(R) + C[ln(R)]³`

where `T` is kelvin and `R` is ohms. The preparation converted Fahrenheit to Celsius and kelvin, converted kilohms to ohms, and formed the least-squares matrix from `1`, `ln(R)`, and `[ln(R)]³`. QR decomposition was used to solve the overdetermined system.

The preliminary cleaned fit, excluding the inconsistent `135.3°F` point, produced:

- `A = 6.97027656353 × 10⁻⁴`
- `B = 2.17168839193 × 10⁻⁴`
- `C = 9.67343541735 × 10⁻⁸`
- Mean absolute residual: `0.080°C`
- Root-mean-square residual: `0.106°C`
- Maximum residual: `0.359°C`

For comparison, fitting all points produced `A = 7.09718023044 × 10⁻⁴`, `B = 2.15317869428 × 10⁻⁴`, and `C = 1.02244525632 × 10⁻⁷`, with larger residuals. These residuals describe agreement with the collected dataset; they are not yet an independent accuracy measurement for the completed thermometer.

The measured `2.1–92.1°C` interval is the model's interpolation region. Values just outside it may still be reasonable, but confidence decreases during extrapolation. The intended 205°F smoking point is slightly above the measured maximum and therefore still requires validation.

#### Divider-resistor analysis

My most common target is 155–160°F, with occasional use around 125–130°F for steak and approximately 205°F for smoking. A divider is most sensitive around the temperature where the NTC resistance is close to the fixed resistance, because the junction voltage is then near half the supply.

The fitted model predicts approximately `18.9 kΩ` at 155°F and `17.2 kΩ` at 160°F, so `18 kΩ, 1%` is the current fixed-resistor candidate. Using the provisional `3.404 V` supply estimate, the expected divider values are:

| Temperature | Fitted NTC resistance | Predicted divider voltage |
|---:|---:|---:|
| 125°F | 34.8 kΩ | 2.244 V |
| 130°F | 31.3 kΩ | 2.162 V |
| 155°F | 18.9 kΩ | 1.746 V |
| 160°F | 17.2 kΩ | 1.664 V |
| 205°F | 7.65 kΩ | 1.015 V |

The 205°F values are extrapolated beyond the current measurement range. The resistor and supply voltage remain provisional until the real parts are measured and the complete divider is tested.

#### FreeRTOS study

I continued the structured FreeRTOS review in the separate `ESP32` learning repository. I covered binary and counting semaphores, mutex ownership, priority inheritance, task notifications, event groups, software timers, ISR-safe APIs, stack monitoring, watchdog behavior, dual-core synchronization, and power-aware blocking.

I clarified the roles of the main synchronization mechanisms:

- A mutex protects a shared resource and has ownership semantics; priority inheritance reduces priority-inversion risk.
- A binary semaphore signals that an event occurred, while a counting semaphore can retain multiple occurrences.
- A task notification is a lightweight direct signal to one task.
- Event groups represent several boolean conditions using bits.
- A software-timer callback runs in the timer-service task rather than as a hardware interrupt. Waking a task makes it Ready; normal priority scheduling still decides when it runs.

For interrupt work, I reinforced that an ISR should do minimal work, use the appropriate `FromISR` API, and request a context switch only when a higher-priority task was awakened. `IRAM_ATTR` is not required on every function associated with interrupts. It applies when code must remain available while flash cache is unavailable, and the entire ISR call path and required data must then be safe for that environment. Using IRAM more strictly remains a future learning choice, not a change already made to the thermometer firmware.

I also learned that a task's stack high-water mark reports the minimum unused stack observed, which provides evidence for sizing the stack with reasonable headroom. Watchdogs help detect tasks that stop yielding or block system progress. On the ESP32-S3's two cores, shared state still requires synchronization; assigning tasks to different cores does not remove race conditions. Blocking tasks rather than polling continuously also improves power use and allows other work to run.

No new FreeRTOS code was committed or tested today. The remaining core study topic is to combine these mechanisms into the final thermometer task architecture; BLE and several optional advanced topics remain for later study.

### Key Design Decisions

- Use the cleaned least-squares Steinhart–Hart fit as a preliminary model, while retaining the original dataset and flagged point for review.
- Treat `2.1–92.1°C` as the currently measured interpolation range.
- Use `18 kΩ, 1%` as the leading divider-resistor candidate because the main accuracy interest is around 155–160°F.
- Do not claim the fit residuals as final thermometer accuracy without independent validation.
- Continue learning FreeRTOS in the separate `ESP32` repository before transferring a task architecture into the working thermometer firmware.

### Connection to the Thermometer Project

The probe is no longer an entirely unknown component. The collected data provides a preliminary resistance model and a rational divider-resistor candidate based on the temperatures the thermometer will measure most often. The next firmware stage can use these coefficients to convert calculated resistance into temperature, but only after the dataset, supply voltage, fixed resistor, and independent validation points are checked.

The FreeRTOS work supplies the design vocabulary for separating sensor acquisition, display, communication, and alarm behavior. Queues or notifications can transfer completed samples, mutexes can protect genuine shared resources, event groups can represent system state, and blocking APIs can prevent CPU starvation and unnecessary power use.

### What I Learned

- A room-temperature resistance can suggest an NTC family but cannot establish its full temperature curve.
- Least-squares fitting uses all available points and exposes inconsistent measurements through residuals.
- Interpolation inside the measured range is more trustworthy than extrapolation beyond it.
- Divider-resistor selection should be optimized for the most important temperature region rather than automatically matching the probe's room-temperature resistance.
- Different FreeRTOS synchronization tools solve different ownership, signaling, and state-coordination problems.
- Software timers are scheduled task-context callbacks, not hardware interrupts.
- ISR work should be deferred to tasks, and multicore execution still requires explicit synchronization.
- Stack high-water marks and watchdogs provide runtime evidence for reliability decisions.

### Open Questions and Risks

- Recheck the flagged `135.3°F` measurement against the source notes or repeat the measurement.
- Preserve the complete cleaned dataset in a machine-readable file before treating the model as reproducible.
- Validate the coefficients with independent temperature-resistance points that were not used in fitting.
- Extend or verify measurements near 205°F before relying on that extrapolated result.
- Measure the actual divider supply and the selected 18 kΩ resistor with a multimeter.
- Quantify the reference thermometer's uncertainty; fit residuals cannot be better evidence than the reference measurements.
- The final FreeRTOS thermometer task architecture has not yet been designed or implemented.

### Next Steps

1. Recheck the suspected outlier and save the verified calibration dataset as CSV.
2. Measure independent validation points, including one near the primary 155–160°F range and one near 205°F.
3. Measure the real supply voltage and 18 kΩ resistor, then build the NTC voltage divider.
4. Implement resistance-to-temperature conversion using the preliminary coefficients with clear range and fault checks.
5. Compare firmware results with the reference thermometer before stating an accuracy figure.
6. Complete the FreeRTOS architecture lesson and decide how sensor, display, communication, and alarm tasks will exchange data.

### Reflection

Today turned the probe characterization plan into an actual dataset and a preliminary mathematical model. The main improvement in my reasoning was learning to distinguish a close fit from independently proven accuracy: small residuals are encouraging, but they do not remove reference-sensor error, transcription risk, or extrapolation uncertainty. The FreeRTOS study reinforced the same engineering habit—choose mechanisms based on their exact behavior and verify them before adding complexity to the main firmware.

---

## Day 12 — December 1, 2026

### Objective

Complete the first end-to-end temperature-measurement path, add basic probe-fault classification, validate the thermistor conversion against real readings, and define the first FreeRTOS task architecture without adding concurrency prematurely.

### Progress

#### Updated calibration model

I extended the probe dataset with seven higher-temperature measurements at 196.4, 199.3, 201.2, 203.3, 206.6, 207.4, and 210.8°F. This expanded the measured range to 35.8–210.8°F and brought the occasional 205°F smoking use case inside the measured range.

The fit continued to exclude the inconsistent `135.3°F → 29.12 kΩ` pair. The updated Steinhart–Hart coefficients used by the firmware are:

- `A = 6.91185836322301 × 10⁻⁴`
- `B = 2.17972892122434 × 10⁻⁴`
- `C = 9.45272223707700 × 10⁻⁸`

The updated fit produced a mean absolute residual of `0.089°C`, RMS residual of `0.122°C`, and maximum residual of `0.415°C` against the calibration data. These remain fit residuals rather than an independently verified system-accuracy specification.

I accepted a nominal 22 kΩ divider resistor as a practical choice. It places the divider midpoint near 147.4°F, reasonably close to the main 155–160°F cooking region while preserving useful range toward higher temperatures. The firmware currently uses `22190 Ω` as a provisional constant, not as a confirmed multimeter measurement of the installed resistor. The supply remains the earlier provisional `3.404125 V` value.

#### Resistance-to-temperature implementation

The `NtcThermistor` component now exposes:

- `voltage_to_resistance(float voltage, float& resistance_ohms)`
- `resistance_to_temperature(float resistance_ohms, float& temperature_celsius)`
- `detect_probe_status(float voltage)`

The temperature conversion validates that resistance is finite and greater than zero, calculates `ln(R)` with resistance in ohms, evaluates the three-coefficient Steinhart–Hart equation, converts kelvin to Celsius, and returns ESP-IDF error codes for invalid arguments or calculated states.

I checked the conversion with several resistance values:

| Resistance | Calculated temperature | Reference/result |
|---:|---:|---|
| 14.40 kΩ | 76.3°C / 169.3°F | Calculation check |
| 147.6 kΩ | 17.13°C / 62.84°F | Reference reading 62.6°F; difference 0.24°F |
| 12.25 kΩ | 81.22°C / 178.20°F | Reference reading 178.9°F; difference 0.70°F |

The two comparisons were close enough to continue with the current model, but they do not replace controlled independent validation.

I then connected the complete measurement chain: ADS1115 averaged voltage, voltage-to-resistance conversion, and resistance-to-temperature conversion. The live NTC measurement produced sensible changing temperatures and was accepted as working for the current development stage. An earlier floating-AIN0 test produced `0.927297 V → 8307.69 Ω → 93.44°C`; the calculation was internally consistent, but the physical reading was invalid because AIN0 was not connected to a defined signal. This reinforced that valid mathematics cannot correct an electrically floating input.

#### Probe-fault detection

I added `ProbeStatus` with four states:

- `Normal`
- `ShortCircuit`
- `OpenCircuit`
- `InvalidReading`

The committed implementation classifies a non-finite voltage as `InvalidReading`, a voltage below `0.05 V` as `ShortCircuit`, and a voltage above `3.354125 V` as `OpenCircuit`. Values between those thresholds are treated as `Normal`. Fault classification occurs before resistance and temperature conversion, preventing an obviously disconnected or shorted probe from being reported as a valid temperature.

I also separated software detection from electrical protection. The detection code reports the observed condition; it does not prevent the circuit condition. With the assumed 22.19 kΩ series resistor and 3.404125 V supply, a probe-side short would be limited to approximately `153 µA`, with about `0.52 mW` dissipated in the resistor. I confirmed that the initial fault detection was complete enough to continue, while debounce or persistence filtering was deferred.

#### Initial FreeRTOS architecture

After reviewing the FreeRTOS concepts studied earlier, I evaluated a two-task stepping stone for the thermometer:

- A sensor task, proposed at priority 5, would own the ADS1115 read, fault detection, resistance conversion, and temperature conversion. It would run every two seconds using `xTaskDelayUntil()`.
- A monitor task, proposed at priority 2, would block waiting for completed readings and log them.
- A one-item latest-reading queue would carry a `TemperatureReading` value containing voltage, resistance, Celsius temperature, probe status, and conversion result. Overwriting the single slot would keep the newest reading without building an obsolete backlog.

I considered using `configASSERT()` when queue or task creation fails. For now, I decided to retain explicit creation-failure checks and cleanup rather than changing the startup policy during the same step. The proposed tasks and queue were reviewed but were not implemented or tested today.

### Key Design Decisions

- Use the updated high-temperature Steinhart–Hart coefficients in the thermistor component.
- Treat `22190 Ω` and `3.404125 V` as provisional constants until independently measured.
- Detect electrical probe faults before attempting resistance or temperature conversion.
- Keep software fault reporting separate from hardware current limiting and protection.
- Introduce FreeRTOS through a minimal two-task, one-queue architecture rather than splitting the application into many tasks immediately.
- Defer changing startup failures to `configASSERT()`; preserve explicit checks and cleanup for the next implementation step.

### Connection to the Thermometer Project

The project now has a working first version of the complete sensing pipeline:

`NTC divider → ADS1115 voltage → resistance → temperature → probe status → serial log`

This is the first point where the firmware can report a live temperature rather than only voltage or resistance. The next architectural step is to move this proven sequential logic into a sensor task and publish complete readings to a separate consumer without changing the underlying measurement calculations.

### What I Learned

- Expanding calibration measurements to the upper use range reduces dependence on extrapolation.
- Steinhart–Hart input units matter: the implemented coefficients expect resistance in ohms and temperature is calculated in kelvin before conversion to Celsius.
- A floating ADC input can produce a believable but physically meaningless result.
- Fault thresholds should be checked before mathematical conversion so open and short circuits are not reported as temperatures.
- Software detection reports a hardware condition; resistor sizing and circuit design provide electrical protection.
- A one-item queue is useful when consumers need the newest sensor state rather than every historical sample.
- Task creation policy is a system-level reliability decision; assertions and recoverable cleanup have different consequences.

### Open Questions and Risks

- Measure the real fixed resistor rather than relying on the provisional `22190 Ω` constant.
- Confirm the divider supply voltage with an independent multimeter.
- Repeat controlled validation against a trusted reference thermometer across the measured range.
- Revisit the strict `< 0.05 V` and `> 3.354125 V` thresholds after observing noise and real connector behavior.
- Decide whether fault status must persist across several samples before raising an alarm.
- The two-task architecture, queue behavior, priorities, stack sizes, and creation-failure paths remain untested.

### Next Steps

1. Implement the proposed `TemperatureReading` structure and one-item queue.
2. Move the working measurement pipeline into a periodic sensor task.
3. Add a blocking monitor task that receives and logs the latest reading.
4. Test normal, disconnected, near-ground, and conversion-error paths at the two-second cadence.
5. Measure the physical divider resistor and supply voltage, then update the constants.
6. Add controlled validation and fault-persistence logic before stating an accuracy or reliability specification.

### Reflection

Today connected the earlier calibration work to the actual firmware and produced the first working live-temperature path. The most important lesson was that a plausible numerical output is not automatically a valid sensor measurement: the floating-input test passed every formula while representing no real temperature. Adding fault classification and planning a small FreeRTOS architecture made the next stage clearer without hiding untested concurrency behind the successful sequential prototype.

---

## Day 13 — December 2, 2026

### Objective

Refactor the working sequential measurement loop into a small FreeRTOS architecture, add a target-temperature alarm path, and replace ADS1115 conversion polling with an interrupt-driven `ALERT/RDY` notification.

### Progress

#### FreeRTOS task and data-flow implementation

I replaced the single application loop with three tasks that exchange copied `TemperatureReading` structures:

- `sensor_task`, priority 5: owns the I²C bus and ADS1115, performs acquisition and conversion, updates system state, and publishes readings.
- `alarm_task`, priority 4: receives the latest reading, evaluates the target temperature, and reports an alarm transition.
- `monitor_task`, priority 2: blocks for readings and logs voltage, resistance, temperature, or probe faults.

`TemperatureReading` carries the measured voltage, calculated resistance, Celsius temperature, `ProbeStatus`, and ESP-IDF conversion result. Separate one-element `monitor_queue` and `alarm_queue` objects use `xQueueOverwrite()`, so each consumer receives the most recent complete value without a growing backlog. An `ApplicationContext` groups both queues and the system event group passed to the tasks.

The event group currently defines:

- `PROBE_FAULT_BIT = BIT0`
- `TARGET_REACHED_BIT = BIT1`

The sensor task sets or clears the probe-fault bit based on the classified reading. The alarm task sets the target bit when a valid normal reading reaches the threshold, clears it otherwise, and logs the alarm only when the state changes from inactive to active.

I kept explicit startup failure handling. If queue, event-group, or task creation fails, `app_main()` logs the failure and deletes resources or tasks that were already created. The task functions still use `configASSERT()` to reject an invalid context pointer, but resource-creation failures are handled explicitly rather than converted to assertions.

#### Queue bug and alarm validation

The first alarm path did not receive data because two queue writes had been joined with the `&&` operator. Once the monitor write succeeded, C++ short-circuit evaluation skipped the alarm-queue write. I corrected this by calling both `xQueueOverwrite()` operations separately and then checking whether either result was not `pdPASS`.

After the correction, the alarm path worked. The source currently uses `30.0°C` as a temporary test threshold, but its comment says “approximately 160°F.” That comment is incorrect: 30°C is 86°F. The earlier intended cooking target was approximately 71°C/160°F, so the test value and comment must be corrected before the alarm is treated as a product setting.

#### Stack measurement and adjustment

I used `uxTaskGetStackHighWaterMark()` to observe minimum remaining stack rather than guessing only from the initial allocations. With the earlier 4096-byte sensor stack and 3072-byte monitor stack, the recorded minimum remaining space was:

- Sensor: `2704 bytes`
- Monitor: `1932 bytes`

Based on that evidence, the committed task sizes were reduced to:

- Sensor: `2560 bytes`
- Alarm: `2048 bytes`
- Monitor: `2048 bytes`

The alarm task reported `860 bytes` remaining and retained its 2048-byte allocation. These measurements are useful evidence, but stack headroom should be measured again after adding the interrupt path, display driver, and future communication features.

#### ADS1115 conversion-ready interrupt

I connected the ADS1115 `ALERT/RDY` output to ESP32-S3 GPIO10 and configured an active-low falling-edge GPIO interrupt. The ADS1115 driver now writes `LoThresh = 0x0000` and `HiThresh = 0x8000`, then selects `ComparatorQueue::AssertAfterOne` so `ALERT/RDY` acts as a conversion-ready output.

The ADC remains in single-shot mode. For each of eight samples, the sensor task:

1. Starts one ADS1115 conversion over I²C.
2. Blocks in `ulTaskNotifyTake()` for up to 250 ms.
3. Receives a direct task notification from the GPIO ISR when `ALERT/RDY` falls.
4. Reads the conversion register and adds the voltage to the average.

The ISR does only minimal work: `vTaskNotifyGiveFromISR()` marks the sensor task ready, and `portYIELD_FROM_ISR()` requests an immediate context switch when the newly awakened sensor task has higher priority. Without that yield, the task may wait until the scheduler's next opportunity; it does not wait for the full notification timeout.

The current ISR is not marked `IRAM_ATTR`, and the ISR service is installed without the IRAM flag. IRAM-safe interrupt handling remains intentionally deferred because this implementation does not require operation while the flash cache is unavailable.

#### Interrupt testing and pull-up investigation

Disabling the GPIO interrupt produced the expected conversion timeout, confirming that the new acquisition path depends on the ISR notification rather than the old configuration-register polling.

Physically disconnecting the `ALERT/RDY` wire was initially misleading because the GPIO input could float and create false falling edges, allowing apparently valid progress. Disconnecting AIN0 similarly produced a floating reading near 0.92 V rather than a reliable fault. These tests showed that disconnect testing must account for the electrical state of every input, not just the software path.

The ADS1115 `ALERT/RDY` output is open drain and therefore needs a pull-up to VDD. The circuit worked without a separate external resistor because the breakout was later measured at approximately `10 kΩ` between `ALERT/RDY` and VDD, confirming an onboard pull-up. GPIO10's internal pull-up is now also enabled as a backup. The two pull-ups operate in parallel; the estimated combined resistance and sink current remain reasonable for the ADS1115 output. The final interrupt-driven measurement path was confirmed working.

### Key Design Decisions

- Give the sensor task sole ownership of the I²C bus and ADC.
- Copy complete readings through separate one-element queues for monitoring and alarms.
- Use event-group bits for system state while queues carry measurement data.
- Keep sensor priority above alarm and monitor priorities.
- Retain single-shot ADS1115 conversions and use `ALERT/RDY` only to replace readiness polling.
- Use direct task notification from the ISR because exactly one sensor task waits for conversion completion.
- Enable the GPIO10 internal pull-up while retaining the breakout's measured onboard pull-up.
- Defer IRAM-safe ISR requirements until the project has a real need for cache-disabled interrupt operation.

### Connection to the Thermometer Project

The firmware now separates measurement, monitoring, and alarm responsibilities while keeping one clear owner for the hardware interface. The sensor task can block while a conversion is running, allowing other tasks to execute instead of repeatedly polling the ADS1115 configuration register.

This creates the foundation for the next user-facing feature. The planned 3.2-inch MSP3218 SPI TFT display can become another consumer of completed readings without taking ownership of the ADC or duplicating temperature calculations.

### What I Learned

- Queue-copy semantics allow tasks to exchange complete readings without sharing the lifetime of a local object.
- C++ short-circuit evaluation can accidentally suppress a required side effect when function calls are combined with `&&` or `||`.
- Stack high-water marks show the minimum unused stack observed and support evidence-based sizing.
- Event groups are useful for state flags, while queues carry structured measurement data.
- An open-drain interrupt output needs a pull-up even though the ISR logic is configured in software.
- A GPIO interrupt wakes a blocked task through the scheduler; the ISR should not perform I²C or temperature calculations.
- Single-shot conversion and interrupt-driven readiness are compatible—the interrupt replaces polling, not the conversion mode.
- A disconnected wire does not automatically create a deterministic logic level; floating inputs can generate believable but false behavior.

### Open Questions and Risks

- Replace the temporary `30.0°C` alarm test threshold and correct the inaccurate “approximately 160°F” comment.
- Set `PROBE_FAULT_BIT` for conversion timeouts and other acquisition errors, not only classified voltage faults.
- Decide whether the internal GPIO10 pull-up should remain enabled once the onboard pull-up is fully characterized.
- Re-measure all task stack high-water marks after adding display and communication code.
- Verify `ALERT/RDY` timing with an oscilloscope or logic analyzer if detailed latency evidence is needed.
- Add cleanup or recovery behavior if sensor-task initialization fails after other tasks have started.
- The MSP3218 display controller, voltage requirements, SPI pins, and driver have not yet been verified.

### Next Steps

1. Correct the production alarm threshold and its Fahrenheit comment.
2. Propagate ADC timeouts and conversion failures into the system fault state.
3. Re-test normal, open-probe, short-probe, and disabled-interrupt behavior.
4. Inspect the 3.2-inch MSP3218 SPI TFT module and identify its controller and required pins.
5. Allocate SPI pins without conflicting with I²C, GPIO10, USB/JTAG, PSRAM, or boot-strapping pins.
6. Add a display task or service that consumes completed temperature readings without accessing the ADS1115 directly.

### Reflection

Today was valuable because the problems were not only coding mistakes—they exposed how C++ evaluation order, GPIO electrical behavior, FreeRTOS scheduling, and an ADC's open-drain output interact. Fixing the skipped alarm-queue write and the misleading floating interrupt test made the design more understandable than if it had worked immediately. The firmware has now moved from one sequential loop to a real multitask and interrupt-driven structure, while still keeping hardware ownership and data flow clear.

