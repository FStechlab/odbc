#include "sparcdb/execution/operator/helper/physical_load.hpp"
#include "sparcdb/execution/operator/helper/physical_transaction.hpp"
#include "sparcdb/execution/operator/helper/physical_update_extensions.hpp"
#include "sparcdb/execution/operator/helper/physical_vacuum.hpp"
#include "sparcdb/execution/operator/schema/physical_alter.hpp"
#include "sparcdb/execution/operator/schema/physical_attach.hpp"
#include "sparcdb/execution/operator/schema/physical_create_schema.hpp"
#include "sparcdb/execution/operator/schema/physical_create_view.hpp"
#include "sparcdb/execution/operator/schema/physical_detach.hpp"
#include "sparcdb/execution/operator/schema/physical_drop.hpp"
#include "sparcdb/execution/physical_plan_generator.hpp"
#include "sparcdb/planner/logical_operator.hpp"
#include "sparcdb/planner/operator/logical_simple.hpp"

namespace sparcdb {

PhysicalOperator &PhysicalPlanGenerator::CreatePlan(LogicalSimple &op) {
	switch (op.type) {
	case LogicalOperatorType::LOGICAL_ALTER:
		return Make<PhysicalAlter>(unique_ptr_cast<ParseInfo, AlterInfo>(std::move(op.info)), op.estimated_cardinality);
	case LogicalOperatorType::LOGICAL_DROP:
		return Make<PhysicalDrop>(unique_ptr_cast<ParseInfo, DropInfo>(std::move(op.info)), op.estimated_cardinality);
	case LogicalOperatorType::LOGICAL_TRANSACTION:
		return Make<PhysicalTransaction>(unique_ptr_cast<ParseInfo, TransactionInfo>(std::move(op.info)),
		                                 op.estimated_cardinality);
	case LogicalOperatorType::LOGICAL_LOAD:
		return Make<PhysicalLoad>(unique_ptr_cast<ParseInfo, LoadInfo>(std::move(op.info)), op.estimated_cardinality);
	case LogicalOperatorType::LOGICAL_ATTACH:
		return Make<PhysicalAttach>(unique_ptr_cast<ParseInfo, AttachInfo>(std::move(op.info)),
		                            op.estimated_cardinality);
	case LogicalOperatorType::LOGICAL_DETACH:
		return Make<PhysicalDetach>(unique_ptr_cast<ParseInfo, DetachInfo>(std::move(op.info)),
		                            op.estimated_cardinality);
	case LogicalOperatorType::LOGICAL_UPDATE_EXTENSIONS:
		return Make<PhysicalUpdateExtensions>(unique_ptr_cast<ParseInfo, UpdateExtensionsInfo>(std::move(op.info)),
		                                      op.estimated_cardinality);
	default:
		throw NotImplementedException("Unimplemented type for logical simple operator");
	}
}

} // namespace sparcdb
