if(NOT DEFINED PROTOC OR NOT DEFINED PLUGIN OR NOT DEFINED PROTO_DIR OR NOT DEFINED OUT_DIR)
    message(FATAL_ERROR "PROTOC, PLUGIN, PROTO_DIR, and OUT_DIR must be defined")
endif()

file(REMOVE_RECURSE "${OUT_DIR}")
file(MAKE_DIRECTORY "${OUT_DIR}")

get_filename_component(PROTOC_DIR "${PROTOC}" DIRECTORY)
set(PROTO_INCLUDES "-I${PROTO_DIR}")
foreach(inc_candidate
    "${PROTOC_DIR}/../include"
    "${PROTOC_DIR}/../../include"
)
    if(EXISTS "${inc_candidate}/google/protobuf/timestamp.proto")
        list(APPEND PROTO_INCLUDES "-I${inc_candidate}")
        break()
    endif()
endforeach()

execute_process(
    COMMAND "${PROTOC}"
        ${PROTO_INCLUDES}
        "--plugin=protoc-gen-unreal_grpc=${PLUGIN}"
        "--unreal_grpc_out=${OUT_DIR}"
        "--unreal_grpc_opt=prefix=TestRpc,api=TESTRPC_API,public_dir=Public/Generated,private_dir=Private/Generated,proto_include_prefix=Proto"
        "${PROTO_DIR}/common.proto"
        "${PROTO_DIR}/sample.proto"
    RESULT_VARIABLE RC
    OUTPUT_VARIABLE STDOUT_LOG
    ERROR_VARIABLE STDERR_LOG
)

if(NOT RC EQUAL 0)
    message(FATAL_ERROR "protoc failed (${RC}):\n${STDOUT_LOG}\n${STDERR_LOG}")
endif()

set(EXPECTED_FILES
    "Public/Generated/TestRpcTypes_Common.h"
    "Public/Generated/TestRpcTypes_Sample.h"
    "Public/Generated/TestRpcClient_SampleService.h"
    "Public/Generated/TestRpcService_SampleService.h"
    "Private/Generated/TestRpcConvert_Common.h"
    "Private/Generated/TestRpcConvert_Common.cpp"
    "Private/Generated/TestRpcConvert_Sample.h"
    "Private/Generated/TestRpcConvert_Sample.cpp"
    "Private/Generated/TestRpcClient_SampleService.cpp"
    "Private/Generated/TestRpcService_SampleService.cpp"
)

foreach(rel IN LISTS EXPECTED_FILES)
    if(NOT EXISTS "${OUT_DIR}/${rel}")
        message(FATAL_ERROR "Missing expected generated file: ${OUT_DIR}/${rel}")
    endif()
endforeach()

file(READ "${OUT_DIR}/Public/Generated/TestRpcTypes_Common.h" COMMON_H)
if(COMMON_H MATCHES "\\.generated\\.h")
    message(FATAL_ERROR "TestRpcTypes_Common.h must not include .generated.h when no UENUMs are present")
endif()

file(READ "${OUT_DIR}/Public/Generated/TestRpcTypes_Sample.h" SAMPLE_H)
foreach(pattern
    "#include \"TestRpcTypes_Common.h\""
    "#include \"TestRpcTypes_Sample.generated.h\""
    "enum class ETestRpc_SmallEnum : int32"
    "enum class ETestRpc_LargeEnum : int32"
    "enum class ETestRpc_Envelope_Kind : int32"
    "struct TESTRPC_API FTestRpc_Envelope_Detail"
    "FString ToJson(bool bAddWhitespace = false, bool bAlwaysPrintPrimitiveFields = false) const;"
    "TOptional<FTestRpc_Envelope_Detail> Detail;"
    "TOptional<FTestRpc_SharedItem> Shared;"
    "TOptional<FDateTime> CreatedAt;"
    "TOptional<int32> MaybeScore;"
    "TArray<FString> Tags;"
    "TMap<FString, int64> Counters;"
    "TArray<uint8> RawPayload;"
)
    string(FIND "${SAMPLE_H}" "${pattern}" POS)
    if(POS EQUAL -1)
        message(FATAL_ERROR "Expected pattern not found in TestRpcTypes_Sample.h: ${pattern}")
    endif()
endforeach()

file(READ "${OUT_DIR}/Public/Generated/TestRpcClient_SampleService.h" CLIENT_H)
foreach(pattern
    "SD::TExpectedFuture<FTestRpc_PingReply> UnaryCall("
    "TSharedPtr<ITestRpcClientReadStream<FTestRpc_PingReply>> ServerStream("
    "TSharedPtr<ITestRpcClientWriteStream<FTestRpc_PingRequest, FTestRpc_PingReply>> ClientStream("
    "TSharedPtr<ITestRpcClientBidiStream<FTestRpc_PingRequest, FTestRpc_PingReply>> BidiStream("
)
    string(FIND "${CLIENT_H}" "${pattern}" POS)
    if(POS EQUAL -1)
        message(FATAL_ERROR "Expected pattern not found in TestRpcClient_SampleService.h: ${pattern}")
    endif()
endforeach()

file(READ "${OUT_DIR}/Public/Generated/TestRpcService_SampleService.h" SERVICE_H)
foreach(pattern
    "virtual SD::TExpectedFuture<FTestRpc_PingReply> UnaryCall("
    "ITestRpcServerContext* Context"
    "TSharedPtr<ITestRpcServerWriteStream<FTestRpc_PingReply>> Stream"
    "TSharedPtr<ITestRpcServerReadStream<FTestRpc_PingRequest, FTestRpc_PingReply>> Stream"
    "TSharedPtr<ITestRpcServerBidiStream<FTestRpc_PingRequest, FTestRpc_PingReply>> Stream"
)
    string(FIND "${SERVICE_H}" "${pattern}" POS)
    if(POS EQUAL -1)
        message(FATAL_ERROR "Expected pattern not found in TestRpcService_SampleService.h: ${pattern}")
    endif()
endforeach()

file(READ "${OUT_DIR}/Private/Generated/TestRpcConvert_Sample.h" CONVERT_H)
foreach(pattern
    "#include \"TestRpcGrpcConvert.h\""
    "inline void ToProto("
    "inline void FromProto("
    "Out.CreatedAt.Emplace()"
    "Out.Detail.Emplace()"
)
    string(FIND "${CONVERT_H}" "${pattern}" POS)
    if(POS EQUAL -1)
        message(FATAL_ERROR "Expected pattern not found in TestRpcConvert_Sample.h: ${pattern}")
    endif()
endforeach()

file(READ "${OUT_DIR}/Private/Generated/TestRpcConvert_Sample.cpp" CONVERT_CPP)
foreach(pattern
    "#include \"TestRpcConvert_Sample.h\""
    "TestRpcGrpcInternal::MessageToJson<"
)
    string(FIND "${CONVERT_CPP}" "${pattern}" POS)
    if(POS EQUAL -1)
        message(FATAL_ERROR "Expected pattern not found in TestRpcConvert_Sample.cpp: ${pattern}")
    endif()
endforeach()

file(READ "${OUT_DIR}/Private/Generated/TestRpcClient_SampleService.cpp" CLIENT_CPP)
foreach(pattern
    "#include \"TestRpcClientReactors.h\""
    "Stub = ::test::sample::SampleService::NewStub(InChannel);"
    "Reactor->RegisterWithOwner(SharedThis(this));"
    "ValidationError = MakeTestRpcError("
)
    string(FIND "${CLIENT_CPP}" "${pattern}" POS)
    if(POS EQUAL -1)
        message(FATAL_ERROR "Expected pattern not found in TestRpcClient_SampleService.cpp: ${pattern}")
    endif()
endforeach()
string(FIND "${CLIENT_CPP}" "ValidationError = FTestRpcError(" DIRECT_ERROR_CTOR_POS)
if(NOT DIRECT_ERROR_CTOR_POS EQUAL -1)
    message(FATAL_ERROR "TestRpcClient_SampleService.cpp must route error construction through MakeTestRpcError, not FTestRpcError(...)")
endif()

file(READ "${OUT_DIR}/Private/Generated/TestRpcService_SampleService.cpp" SERVICE_CPP)
foreach(pattern
    "#include \"TestRpcServerReactors.h\""
    "switch (Expected.GetState())"
    "Reactor->Finish(grpc::Status());"
    "ESPMode::ThreadSafe>(*Context);"
    "Reactor->RegisterWithOwner(Owner->SharedThis(Owner));"
)
    string(FIND "${SERVICE_CPP}" "${pattern}" POS)
    if(POS EQUAL -1)
        message(FATAL_ERROR "Expected pattern not found in TestRpcService_SampleService.cpp: ${pattern}")
    endif()
endforeach()

message(STATUS "protoc-gen-unreal_grpc smoke test passed!")
