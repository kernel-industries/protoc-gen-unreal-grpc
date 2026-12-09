#pragma once

#include <string>

namespace unreal_grpc
{

struct GeneratorOptions
{
	// Prefix for generated Unreal types, classes, and filenames (e.g. "MyRpc").
	// Produces:
	//   Structs:  F<Prefix>_<Message>
	//   Enums:    E<Prefix>_<Enum>
	//   Clients:  F<Prefix>Client_<Service>
	//   Services: F<Prefix>Service_<Service>
	//   Files:    <Prefix>Types_<FileStem>.h, <Prefix>Client_<Service>.{h,cpp}, ...
	std::string prefix = "UnrealRpc";

	// Optional Unreal module DLL export macro (e.g. "MYRPC_API").
	std::string api_macro;

	// Relative output subdirectories under --unreal_grpc_out.
	std::string public_dir = "Public";
	std::string private_dir = "Private";

	// Optional include path prefix for protoc-generated .pb.h / .grpc.pb.h files (e.g. "Proto/").
	std::string proto_include_prefix;

	// Platform-agnostic include guard headers wrapping third-party protobuf/gRPC headers.
	std::string pre_grpc_include = "PreGrpcIncludes.h";
	std::string post_grpc_include = "PostGrpcIncludes.h";

	// Header providing SD::TExpectedFuture<T> and SD::MakeErrorFuture<T>.
	std::string expected_future_include = "ExpectedFuture.h";

	// Controls whether client and/or server service wrappers are emitted.
	bool emit_client = true;
	bool emit_service = true;

	std::string ApiPrefixWithSpace() const;
	std::string JoinPublicPath(const std::string& filename) const;
	std::string JoinPrivatePath(const std::string& filename) const;
	std::string JoinProtoInclude(const std::string& proto_header) const;
};

bool ParseOptions(const std::string& parameter, GeneratorOptions* out_options, std::string* error);

} // namespace unreal_grpc
