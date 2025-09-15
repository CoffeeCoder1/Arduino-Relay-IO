#include "Arduino.h"
#include <SerialCommands.h>

#ifndef LED_BUILTIN
#define LED_BUILTIN 13
#endif

struct SensePin {
	int pin;
	bool state;

	SensePin(int pin) {
		this->pin = pin;
	}
};

// What serial baudrate should this communicate at?
const long serialBaudrate = 115200;

// The pins that the relays are connected to
const int relayPins[] = {LED_BUILTIN, 2};

// The pins that the sense contacts are connected to
SensePin* sensePins[1];

//Create a 32 bytes static buffer to be used exclusive by SerialCommands object.
//The size should accomodate command token, arguments, termination sequence and string delimeter \0 char.
char serial_command_buffer_[32];

//Creates SerialCommands object attached to Serial
//working buffer = serial_command_buffer_
//command delimeter: Cr & Lf
//argument delimeter: SPACE
SerialCommands serial_commands_(&Serial, serial_command_buffer_, sizeof(serial_command_buffer_), "\r\n", " ");

// Sets a relay's state
void cmd_set(SerialCommands* sender) {
	//Note: Every call to Next moves the pointer to next parameter
	char* port_str = sender->Next();
	if (port_str == NULL) {
		sender->GetSerial()->println("ERROR NO_PORT");
		return;
	}

	int port = atoi(port_str);
	if (port < 0 || port > ((sizeof(relayPins) / sizeof(relayPins[0])) - 1)) {
		sender->GetSerial()->println("ERROR PORT_OUT_OF_RANGE");
	}

	char* state_str = sender->Next();
	if (state_str == NULL) {
		sender->GetSerial()->println("ERROR NO_STATE");
		return;
	}

	bool state;
	if (strcmp(state_str, "ON") == 0) {
		state = LOW;
	} else if (strcmp(state_str, "OFF") == 0) {
		state = HIGH;
	} else {
		sender->GetSerial()->println("ERROR STATE_INVALID");
		return;
	}

	digitalWrite(relayPins[port], state);

	sender->GetSerial()->println("READY");
}

void cmd_unrecognized(SerialCommands* sender, const char* cmd) {
	sender->GetSerial()->print("ERROR CMD_UNRECOGNIZED [");
	sender->GetSerial()->print(cmd);
	sender->GetSerial()->println("]");
}

SerialCommand cmd_set_("SET", cmd_set);

void setup() {
	// Define the sense pins
	sensePins[0] = new SensePin(3);

	// Set up serial
	Serial.begin(serialBaudrate);

	// Set up serial commands
	serial_commands_.SetDefaultHandler(cmd_unrecognized);
	serial_commands_.AddCommand(&cmd_set_);

	// Set up the relays
	for (int pin : relayPins) {
		pinMode(pin, OUTPUT);
		digitalWrite(pin, HIGH);
	}

	// Set up the sense pins
	for (SensePin* pin : sensePins) {
		pinMode(pin->pin, INPUT_PULLUP);
		Serial.println(pin->pin);
	}

	Serial.println("READY");
}

void loop() {
	// Read serial commands
	serial_commands_.ReadSerial();

	// Check on the sense pins
	int index = 0;
	for (SensePin* pin : sensePins) {
		bool state = digitalRead(pin->pin);
		if (state != pin->state) {
			Serial.print("SENSE ");
			Serial.print(index);
			Serial.println(state ? " OFF" : " ON");
			pin->state = state;
		}
		index++;
	}

	// Wait a bit for hysterisis
	delay(10);
}

