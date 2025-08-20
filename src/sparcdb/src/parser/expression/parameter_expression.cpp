#include "sparcdb/parser/expression/parameter_expression.hpp"

#include "sparcdb/common/exception.hpp"
#include "sparcdb/common/types/hash.hpp"
#include "sparcdb/common/to_string.hpp"

#include "sparcdb/common/serializer/serializer.hpp"
#include "sparcdb/common/serializer/deserializer.hpp"

namespace sparcdb {

ParameterExpression::ParameterExpression()
    : ParsedExpression(ExpressionType::VALUE_PARAMETER, ExpressionClass::PARAMETER) {
}

string ParameterExpression::ToString() const {
	return "$" + identifier;
}

unique_ptr<ParsedExpression> ParameterExpression::Copy() const {
	auto copy = make_uniq<ParameterExpression>();
	copy->identifier = identifier;
	copy->CopyProperties(*this);
	return std::move(copy);
}

bool ParameterExpression::Equal(const ParameterExpression &a, const ParameterExpression &b) {
	return StringUtil::CIEquals(a.identifier, b.identifier);
}

hash_t ParameterExpression::Hash() const {
	hash_t result = ParsedExpression::Hash();
	return CombineHash(sparcdb::Hash(identifier.c_str(), identifier.size()), result);
}

} // namespace sparcdb
