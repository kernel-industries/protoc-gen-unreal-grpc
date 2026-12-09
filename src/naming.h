#pragma once

#include <string>

#include <google/protobuf/descriptor.h>

#include "options.h"

namespace unreal_grpc
{

// Returns true if the file is a well-known google/protobuf/* file handled directly by built-in UE mappings.
bool IsWellKnownProtoFile(const google::protobuf::FileDescriptor* file);

// Returns true if the message is google.protobuf.Timestamp.
bool IsTimestampMessage(const google::protobuf::Descriptor* desc);

// Returns true if the message is google.protobuf.Empty.
bool IsEmptyMessage(const google::protobuf::Descriptor* desc);

// Converts a proto identifier or filename stem to Unreal PascalCase (e.g. "loginQueueToken" -> "LoginQueueToken",
// "Int_32" -> "Int_32", "unrealClientProxy" -> "UnrealClientProxy").
std::string FileStemPascalCase(const google::protobuf::FileDescriptor* file);

// Returns the proto file's relative path without ".proto" (used for .pb.h / .grpc.pb.h includes).
std::string ProtoFileBasePath(const google::protobuf::FileDescriptor* file);

// Converts a proto field name to an Unreal C++ struct member name.
std::string UnrealFieldName(const google::protobuf::FieldDescriptor* field);

// Returns the protobuf C++ generated getter/setter base name (lowercased + C++ keyword disambiguation).
std::string ProtoCppFieldName(const google::protobuf::FieldDescriptor* field);

// Returns the C++ qualified protobuf type name (e.g. "::pkg::Msg::Nested" or "::Msg").
std::string ProtoCppQualifiedName(const google::protobuf::Descriptor* desc);
std::string ProtoCppQualifiedName(const google::protobuf::EnumDescriptor* desc);
std::string ProtoCppQualifiedName(const google::protobuf::ServiceDescriptor* desc);

// Returns the flattened Unreal struct/enum/client/service names.
std::string UnrealStructName(const google::protobuf::Descriptor* desc, const GeneratorOptions& opts);
std::string UnrealEnumName(const google::protobuf::EnumDescriptor* desc, const GeneratorOptions& opts);
std::string UnrealClientClassName(const google::protobuf::ServiceDescriptor* desc, const GeneratorOptions& opts);
std::string UnrealServiceClassName(const google::protobuf::ServiceDescriptor* desc, const GeneratorOptions& opts);

// Returns generated header/source filenames (without public_dir/private_dir prefix).
std::string TypesHeaderFilename(const google::protobuf::FileDescriptor* file, const GeneratorOptions& opts);
std::string TypesHeaderStem(const google::protobuf::FileDescriptor* file, const GeneratorOptions& opts);
std::string ConvertHeaderFilename(const google::protobuf::FileDescriptor* file, const GeneratorOptions& opts);
std::string ConvertSourceFilename(const google::protobuf::FileDescriptor* file, const GeneratorOptions& opts);
std::string ClientHeaderFilename(const google::protobuf::ServiceDescriptor* service, const GeneratorOptions& opts);
std::string ClientSourceFilename(const google::protobuf::ServiceDescriptor* service, const GeneratorOptions& opts);
std::string ServiceHeaderFilename(const google::protobuf::ServiceDescriptor* service, const GeneratorOptions& opts);
std::string ServiceSourceFilename(const google::protobuf::ServiceDescriptor* service, const GeneratorOptions& opts);

// Returns "uint8" when all enum values fit in [0, 255], otherwise "int32".
std::string UnrealEnumUnderlyingType(const google::protobuf::EnumDescriptor* desc);

// Returns true if the field uses TOptional<T> in Unreal structs (proto3 explicit presence: singular messages and
// proto3 optional scalars/enums).
bool IsOptionalUnrealField(const google::protobuf::FieldDescriptor* field);

// Returns the Unreal C++ scalar/message/enum type for a single element (ignoring repeated/optional/map wrappers).
std::string UnrealElementType(const google::protobuf::FieldDescriptor* field, const GeneratorOptions& opts);

// Returns the complete Unreal C++ member type for a field (including TArray/TMap/TOptional).
std::string UnrealFieldType(const google::protobuf::FieldDescriptor* field, const GeneratorOptions& opts);

// Returns the default member initializer (e.g. " = 0", " = 0.0f", " = E...::Value"), or empty for default-constructed
// containers/structs/optionals.
std::string UnrealFieldDefaultInitializer(const google::protobuf::FieldDescriptor* field, const GeneratorOptions& opts);

} // namespace unreal_grpc
