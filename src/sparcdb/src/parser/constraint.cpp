#include "sparcdb/parser/constraint.hpp"

#include "sparcdb/common/printer.hpp"
#include "sparcdb/parser/constraints/list.hpp"

namespace sparcdb {

Constraint::Constraint(ConstraintType type) : type(type) {
}

Constraint::~Constraint() {
}

void Constraint::Print() const {
	Printer::Print(ToString());
}

} // namespace sparcdb
