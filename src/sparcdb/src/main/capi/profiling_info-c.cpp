#include "sparcdb/main/capi/capi_internal.hpp"

using sparcdb::Connection;
using sparcdb::SparcDB;
using sparcdb::EnumUtil;
using sparcdb::MetricsType;
using sparcdb::optional_ptr;
using sparcdb::ProfilingNode;

sparcdb_profiling_info sparcdb_get_profiling_info(sparcdb_connection connection) {
	if (!connection) {
		return nullptr;
	}
	Connection *conn = reinterpret_cast<Connection *>(connection);
	optional_ptr<ProfilingNode> profiling_info;
	try {
		profiling_info = conn->GetProfilingTree();
	} catch (std::exception &ex) {
		return nullptr;
	}

	ProfilingNode *profiling_info_ptr = profiling_info.get();
	return reinterpret_cast<sparcdb_profiling_info>(profiling_info_ptr);
}

sparcdb_value sparcdb_profiling_info_get_value(sparcdb_profiling_info info, const char *key) {
	if (!info) {
		return nullptr;
	}
	auto &node = *reinterpret_cast<sparcdb::ProfilingNode *>(info);
	auto &profiling_info = node.GetProfilingInfo();
	auto key_enum = EnumUtil::FromString<MetricsType>(sparcdb::StringUtil::Upper(key));
	if (!profiling_info.Enabled(profiling_info.settings, key_enum)) {
		return nullptr;
	}

	auto str = profiling_info.GetMetricAsString(key_enum);
	return sparcdb_create_varchar_length(str.c_str(), strlen(str.c_str()));
}

sparcdb_value sparcdb_profiling_info_get_metrics(sparcdb_profiling_info info) {
	if (!info) {
		return nullptr;
	}

	auto &node = *reinterpret_cast<sparcdb::ProfilingNode *>(info);
	auto &profiling_info = node.GetProfilingInfo();

	sparcdb::InsertionOrderPreservingMap<sparcdb::string> metrics_map;
	for (const auto &metric : profiling_info.metrics) {
		auto key = EnumUtil::ToString(metric.first);
		if (!profiling_info.Enabled(profiling_info.settings, metric.first)) {
			continue;
		}

		if (key == EnumUtil::ToString(MetricsType::OPERATOR_TYPE)) {
			auto type = sparcdb::PhysicalOperatorType(metric.second.GetValue<uint8_t>());
			metrics_map[key] = EnumUtil::ToString(type);
		} else {
			metrics_map[key] = metric.second.ToString();
		}
	}

	auto map = sparcdb::Value::MAP(metrics_map);
	return reinterpret_cast<sparcdb_value>(new sparcdb::Value(map));
}

idx_t sparcdb_profiling_info_get_child_count(sparcdb_profiling_info info) {
	if (!info) {
		return 0;
	}
	auto &node = *reinterpret_cast<sparcdb::ProfilingNode *>(info);
	return node.GetChildCount();
}

sparcdb_profiling_info sparcdb_profiling_info_get_child(sparcdb_profiling_info info, idx_t index) {
	if (!info) {
		return nullptr;
	}
	auto &node = *reinterpret_cast<sparcdb::ProfilingNode *>(info);
	if (index >= node.GetChildCount()) {
		return nullptr;
	}

	ProfilingNode *profiling_info_ptr = node.GetChild(index).get();
	return reinterpret_cast<sparcdb_profiling_info>(profiling_info_ptr);
}
