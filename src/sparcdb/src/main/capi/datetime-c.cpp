#include "sparcdb/main/capi/capi_internal.hpp"
#include "sparcdb/common/numeric_utils.hpp"
#include "sparcdb/common/types/date.hpp"
#include "sparcdb/common/types/time.hpp"
#include "sparcdb/common/types/timestamp.hpp"

using sparcdb::Date;
using sparcdb::Time;
using sparcdb::Timestamp;

using sparcdb::date_t;
using sparcdb::dtime_t;
using sparcdb::timestamp_ms_t;
using sparcdb::timestamp_ns_t;
using sparcdb::timestamp_sec_t;
using sparcdb::timestamp_t;

sparcdb_date_struct sparcdb_from_date(sparcdb_date date) {
	int32_t year, month, day;
	Date::Convert(date_t(date.days), year, month, day);

	sparcdb_date_struct result;
	result.year = year;
	result.month = sparcdb::UnsafeNumericCast<int8_t>(month);
	result.day = sparcdb::UnsafeNumericCast<int8_t>(day);
	return result;
}

sparcdb_date sparcdb_to_date(sparcdb_date_struct date) {
	sparcdb_date result;
	result.days = Date::FromDate(date.year, date.month, date.day).days;
	return result;
}

bool sparcdb_is_finite_date(sparcdb_date date) {
	return Date::IsFinite(date_t(date.days));
}

sparcdb_time_struct sparcdb_from_time(sparcdb_time time) {
	int32_t hour, minute, second, micros;
	Time::Convert(dtime_t(time.micros), hour, minute, second, micros);

	sparcdb_time_struct result;
	result.hour = sparcdb::UnsafeNumericCast<int8_t>(hour);
	result.min = sparcdb::UnsafeNumericCast<int8_t>(minute);
	result.sec = sparcdb::UnsafeNumericCast<int8_t>(second);
	result.micros = micros;
	return result;
}

sparcdb_time_tz_struct sparcdb_from_time_tz(sparcdb_time_tz input) {
	sparcdb_time_tz_struct result;
	sparcdb_time time;

	sparcdb::dtime_tz_t time_tz(input.bits);

	time.micros = time_tz.time().micros;

	result.time = sparcdb_from_time(time);
	result.offset = time_tz.offset();
	return result;
}

sparcdb_time_tz sparcdb_create_time_tz(int64_t micros, int32_t offset) {
	sparcdb_time_tz time;
	time.bits = sparcdb::dtime_tz_t(sparcdb::dtime_t(micros), offset).bits;
	return time;
}

sparcdb_time sparcdb_to_time(sparcdb_time_struct time) {
	sparcdb_time result;
	result.micros = Time::FromTime(time.hour, time.min, time.sec, time.micros).micros;
	return result;
}

sparcdb_timestamp_struct sparcdb_from_timestamp(sparcdb_timestamp ts) {
	date_t date;
	dtime_t time;
	Timestamp::Convert(timestamp_t(ts.micros), date, time);

	sparcdb_date ddate;
	ddate.days = date.days;

	sparcdb_time dtime;
	dtime.micros = time.micros;

	sparcdb_timestamp_struct result;
	result.date = sparcdb_from_date(ddate);
	result.time = sparcdb_from_time(dtime);
	return result;
}

sparcdb_timestamp sparcdb_to_timestamp(sparcdb_timestamp_struct ts) {
	date_t date = date_t(sparcdb_to_date(ts.date).days);
	dtime_t time = dtime_t(sparcdb_to_time(ts.time).micros);

	sparcdb_timestamp result;
	result.micros = Timestamp::FromDatetime(date, time).value;
	return result;
}

bool sparcdb_is_finite_timestamp(sparcdb_timestamp ts) {
	return Timestamp::IsFinite(timestamp_t(ts.micros));
}

bool sparcdb_is_finite_timestamp_s(sparcdb_timestamp_s ts) {
	return Timestamp::IsFinite(timestamp_sec_t(ts.seconds));
}

bool sparcdb_is_finite_timestamp_ms(sparcdb_timestamp_ms ts) {
	return Timestamp::IsFinite(timestamp_ms_t(ts.millis));
}

bool sparcdb_is_finite_timestamp_ns(sparcdb_timestamp_ns ts) {
	return Timestamp::IsFinite(timestamp_ns_t(ts.nanos));
}
