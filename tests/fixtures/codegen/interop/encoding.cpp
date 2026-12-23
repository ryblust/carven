#include <carven/api/workflow.hpp>

namespace workflow = carven::api::workflow;

int main() {
    const auto result = workflow::collect();
    const auto* error = result.failure_if<workflow::BadEncoding>();
    return error && error->code == 17 && !result.failure_if<workflow::RecordTooLong>() ? 0 : 1;
}
