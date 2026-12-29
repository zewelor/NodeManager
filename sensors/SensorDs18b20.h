/*
* The MySensors Arduino library handles the wireless radio link and protocol
* between your home built sensors/actuators and HA controller of choice.
* The sensors forms a self healing radio network with optional repeaters. Each
* repeater and gateway builds a routing tables in EEPROM which keeps track of the
* network topology allowing messages to be routed to nodes.
*
* Created by Henrik Ekblad <henrik.ekblad@mysensors.org>
* Copyright (C) 2013-2017 Sensnology AB
* Full contributor list: https://github.com/mysensors/Arduino/graphs/contributors
*
* Documentation: http://www.mysensors.org
* Support Forum: http://forum.mysensors.org
*
* This program is free software; you can redistribute it and/or
* modify it under the terms of the GNU General Public License
* version 2 as published by the Free Software Foundation.
*/
#ifndef SensorDs18b20_h
#define SensorDs18b20_h

/*
SensorDs18b20
*/

#include <OneWire.h>
#include <DallasTemperature.h>

class SensorDs18b20: public Sensor {
protected:
	bool _sleep_during_conversion = false;
	DallasTemperature* _sensors;

public:
	SensorDs18b20(int8_t pin, uint8_t child_id = 0): Sensor(pin) {
		_name = "DS18B20";
		// initialize the library
		OneWire* oneWire = new OneWire(_pin);
		_sensors = new DallasTemperature(oneWire);
		// initialize the sensors
		_sensors->begin();
		// register a new child for each sensor on the bus
		for(int i = 0; i < _sensors->getDeviceCount(); i++) {
			char* address = new char[17];
			_getAddress(i,address);
			new Child(this,FLOAT,nodeManager.getAvailableChildId(child_id+i),S_TEMP,V_TEMP,address);
		}
	};

	// returns the sensor's resolution in bits
	int getResolution() {
		return _sensors->getResolution();
	};
	// [101] set the sensor's resolution in bits
	void setResolution(int value) {
		_sensors->setResolution(value);
	};
	// [102] sleep while DS18B20 calculates temperature (default: false)
	void setSleepDuringConversion(bool value) {
		_sleep_during_conversion = value;
	};
	
	// define what to do during setup
	void onSetup() {
		for (int i = 1; i <= children.size(); i++) {
			char address[17];
			_getAddress(i-1,address);
			if (address[0]) nodeManager.sendMessage(children.get(i)->getChildId(),V_ID,address);
		}
	};

	// define what to do during loop
	void onLoop(Child* child) {
		int index = -1;
		// get the index of the requested child
		for (int i = 1; i <= children.size(); i++) {
			if (children.get(i) == child) index = i-1;
		}
		// do not wait for conversion, will sleep manually during it
		if (_sleep_during_conversion) _sensors->setWaitForConversion(false);
		// request the temperature
		_sensors->requestTemperaturesByIndex(index);
		if (_sleep_during_conversion) {
			// calculate conversion time and sleep
			int16_t conversion_time = _sensors->millisToWaitForConversion(_sensors->getResolution());
			sleep(conversion_time);
		}
		// read the temperature
		float temperature = _sensors->getTempCByIndex(index);
		if (temperature == -127.00 || temperature == 85.00) return;
		// convert it
		temperature = nodeManager.celsiusToFahrenheit(temperature);
		// store the value
		child->setValue(temperature);
	};
	
#if NODEMANAGER_OTA_CONFIGURATION == ON
	// define what to do when receiving an OTA configuration request
	void onOTAConfiguration(ConfigurationRequest* request) {
		switch(request->getFunction()) {
		case 101: setResolution(request->getValueInt()); break;
		case 102: setSleepDuringConversion(request->getValueInt()); break;
		default: return;
		}
	};
#endif

protected:
	// return the address of a device
	void _getAddress(int index, char* charAddr) {
		DeviceAddress device_address;
		if (!_sensors->getAddress(device_address,index)) {
			charAddr[0] = 0;
			return;
		}
		const char* hex = "0123456789ABCDEF";
		for (uint8_t i = 0; i < 8; ++i) {
			charAddr[2 * i] = hex[device_address[i] >> 4];
			charAddr[2 * i + 1] = hex[device_address[i] & 15];
		}
		charAddr[16] = 0;
	};
};
#endif