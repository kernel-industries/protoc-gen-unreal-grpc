# protoc-gen-unreal-grpc

Standalone native C++ `protoc` plugin that generates Unreal Engine C++ wrappers (types, reflected `UENUM`s, Protobuf conversion helpers, asynchronous gRPC client stubs, and gRPC callback service base classes) from `.proto` schemas.

## Features

- **Zero gRPC/Protobuf header leakage into public Unreal headers:** Generated `Public/` headers depend only on Unreal types (`FString`, `TArray`, `TMap`, `TOptional`, `FDateTime`, `UENUM`) and never include `<grpcpp/...>` or `*.pb.h`.
- **Full Proto3 schema support:**
  - Top-level and nested `enum`s emitted as Unreal `UENUM()` (`: int32`), emitting `<Stem>.generated.h` only when enums exist.
  - Topologically sorted plain C++ message structs with explicit presence mapped to `TOptional<T>` (singular submessages, `google.protobuf.Timestamp` -> `TOptional<FDateTime>`, and `proto3 optional` scalars/enums).
  - `bytes` -> `TArray<uint8>`, `repeated` -> `TArray<T>`, `map<K, V>` -> `TMap<K, V>`, cross-file `import`s, and nested messages.
- **All four gRPC streaming patterns:** Generates both asynchronous client stubs and callback service base classes covering unary, server-streaming, client-streaming, and bidirectional-streaming RPCs.
- **Configurable naming:** Parameterized via `--unreal_grpc_opt` so any Unreal module/plugin can select its own type prefix, DLL export macro, output layout, and gRPC include guards.

## Usage

```bash
protoc \
  -I path/to/protos \
  --plugin=protoc-gen-unreal_grpc=/path/to/protoc-gen-unreal_grpc \
  --unreal_grpc_out=path/to/Module/Source/MyRpc \
  --unreal_grpc_opt=prefix=MyRpc,api=MYRPC_API,public_dir=Public/Generated,private_dir=Private/Generated,proto_include_prefix=Proto \
  path/to/protos/service.proto
```

### Plugin Options (`--unreal_grpc_opt`)

| Option | Default | Description |
| --- | --- | --- |
| `prefix` | `UnrealRpc` | Prefix for generated types (`F<Prefix>_*`, `E<Prefix>_*`), classes (`F<Prefix>Client_*`, `F<Prefix>Service_*`), and filenames. |
| `api` | *(empty)* | Optional Unreal module API export macro (e.g. `MYRPC_API`). |
| `public_dir` | `Public` | Output subdirectory under `--unreal_grpc_out` for public headers. |
| `private_dir` | `Private` | Output subdirectory under `--unreal_grpc_out` for private conversion headers and `.cpp` files. |
| `proto_include_prefix` | *(empty)* | Optional include prefix for protoc-generated `*.pb.h` / `*.grpc.pb.h` headers inside generated `.cpp` files. |
| `pre_grpc_include` | `PreGrpcIncludes.h` | Guard header included before third-party protobuf/gRPC headers. |
| `post_grpc_include` | `PostGrpcIncludes.h` | Guard header included after third-party protobuf/gRPC headers. |
| `expected_future_include` | `ExpectedFuture.h` | Header providing `SD::TExpectedFuture<T>` and `SD::MakeErrorFuture<T>`. |
| `emit_client` | `true` | Emit client stub wrappers for each `service`. |
| `emit_service` | `true` | Emit server callback service base classes for each `service`. |

## Building from Source

Requires CMake 3.20+, a C++17 compiler, and `protobuf` (`libprotoc` + `libprotobuf`).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/protobuf
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

## License

MIT — see [LICENSE](LICENSE).
