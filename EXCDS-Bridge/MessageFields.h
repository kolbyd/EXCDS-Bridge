#pragma once

#include "sio_message.h"

#include <stdexcept>
#include <string>
#include <vector>

inline sio::message::ptr RequireObjectField(const sio::message::ptr& msg, const char* key)
{
	if (!msg || msg->get_flag() != sio::message::flag_object) {
		throw std::runtime_error("Payload is not an object");
	}
	auto& map = msg->get_map();
	const auto it = map.find(key);
	if (it == map.end() || !it->second) {
		throw std::runtime_error(std::string("Missing field ") + key);
	}
	return it->second;
}

inline std::string RequireObjectString(const sio::message::ptr& msg, const char* key)
{
	const auto field = RequireObjectField(msg, key);
	if (field->get_flag() != sio::message::flag_string) {
		throw std::runtime_error(std::string("Field ") + key + " is not a string");
	}
	return field->get_string();
}

inline int RequireObjectInt(const sio::message::ptr& msg, const char* key)
{
	const auto field = RequireObjectField(msg, key);
	if (field->get_flag() == sio::message::flag_integer) {
		return static_cast<int>(field->get_int());
	}
	if (field->get_flag() == sio::message::flag_double) {
		const double value = field->get_double();
		if (value == static_cast<double>(static_cast<int>(value))) {
			return static_cast<int>(value);
		}
	}
	throw std::runtime_error(std::string("Field ") + key + " is not an integer");
}

inline bool RequireObjectBool(const sio::message::ptr& msg, const char* key)
{
	const auto field = RequireObjectField(msg, key);
	if (field->get_flag() != sio::message::flag_boolean) {
		throw std::runtime_error(std::string("Field ") + key + " is not a boolean");
	}
	return field->get_bool();
}

inline const std::vector<sio::message::ptr>& RequireObjectVector(const sio::message::ptr& msg, const char* key)
{
	const auto field = RequireObjectField(msg, key);
	if (field->get_flag() != sio::message::flag_array) {
		throw std::runtime_error(std::string("Field ") + key + " is not an array");
	}
	return field->get_vector();
}
