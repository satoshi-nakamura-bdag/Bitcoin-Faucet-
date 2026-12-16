cmake_minimum_required(VERSION 3.22.1)
project(btcn_android_node_runtime C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(NOT DEFINED OPENSSL_ROOT_DIR)
    message(FATAL_ERROR "OPENSSL_ROOT_DIR must point to the Android OpenSSL installation.")
endif()
foreach(required_file include/openssl/evp.h lib/libcrypto.a lib/libssl.a)
    if(NOT EXISTS "${OPENSSL_ROOT_DIR}/${required_file}")
        message(FATAL_ERROR "Missing Android OpenSSL file: ${OPENSSL_ROOT_DIR}/${required_file}")
    endif()
endforeach()
add_library(crypto STATIC IMPORTED)
set_target_properties(crypto PROPERTIES IMPORTED_LOCATION "${OPENSSL_ROOT_DIR}/lib/libcrypto.a" INTERFACE_INCLUDE_DIRECTORIES "${OPENSSL_ROOT_DIR}/include")
add_library(ssl STATIC IMPORTED)
set_target_properties(ssl PROPERTIES IMPORTED_LOCATION "${OPENSSL_ROOT_DIR}/lib/libssl.a" INTERFACE_INCLUDE_DIRECTORIES "${OPENSSL_ROOT_DIR}/include")
set(BTCN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../../")
set(BTCN_CORE_SOURCES
    "${BTCN_ROOT}/src/supply.c"
    "${BTCN_ROOT}/src/device.c"
    "${BTCN_ROOT}/src/device_entitlement.c"
    "${BTCN_ROOT}/src/amount.c"
    "${BTCN_ROOT}/src/block.c"
    "${BTCN_ROOT}/src/block_v1.c"
    "${BTCN_ROOT}/src/merkle.c"
    "${BTCN_ROOT}/src/crypto.c"
    "${BTCN_ROOT}/src/post_quantum.c"
    "${BTCN_ROOT}/src/transaction.c"
    "${BTCN_ROOT}/src/utxo.c"
    "${BTCN_ROOT}/src/wallet_keys.c"
    "${BTCN_ROOT}/src/wallet_hybrid.c"
    "${BTCN_ROOT}/src/wallet.c"
    "${BTCN_ROOT}/src/p2p.c"
    "${BTCN_ROOT}/src/p2p_handshake.c"
    "${BTCN_ROOT}/src/p2p_inventory.c"
    "${BTCN_ROOT}/src/p2p_messages.c"
    "${BTCN_ROOT}/src/p2p_headers.c"
    "${BTCN_ROOT}/src/p2p_requests.c"
    "${BTCN_ROOT}/src/p2p_peers.c"
    "${BTCN_ROOT}/src/p2p_session.c"
    "${BTCN_ROOT}/src/eligibility.c"
    "${BTCN_ROOT}/src/proposer.c"
    "${BTCN_ROOT}/src/bft.c"
    "${BTCN_ROOT}/src/bft_hybrid.c"
    "${BTCN_ROOT}/src/pof_participation.c"
    "${BTCN_ROOT}/src/btcn_participation_event_v2.c"
    "${BTCN_ROOT}/src/btcn_p2p_sync_v2.c"
    "${BTCN_ROOT}/src/btcn_peer_discovery_v1.c"
    "${BTCN_ROOT}/src/btcn_peer_book_v1.c"
    "${BTCN_ROOT}/src/btcn_bft_commit.c"
    "${BTCN_ROOT}/src/btcn_header_store.c"
    "${BTCN_ROOT}/src/btcn_block_store_v1.c"
    "${BTCN_ROOT}/apps/node/main.c"
    native_node_jni.c
)
add_library(btcn_node_runtime SHARED ${BTCN_CORE_SOURCES})
target_include_directories(btcn_node_runtime PRIVATE "${BTCN_ROOT}/include" "${OPENSSL_ROOT_DIR}/include")
target_link_libraries(btcn_node_runtime PRIVATE ssl crypto log dl)
target_compile_options(btcn_node_runtime PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_link_options(btcn_node_runtime PRIVATE "-Wl,-z,max-page-size=16384")

add_library(btcF_wallet SHARED
    native_wallet.c
    "${BTCN_ROOT}/src/wallet_keys.c"
    "${BTCN_ROOT}/src/wallet.c"
)
target_include_directories(btcF_wallet PRIVATE "${BTCN_ROOT}/include" "${OPENSSL_ROOT_DIR}/include")
target_link_libraries(btcF_wallet PRIVATE crypto log dl)
target_compile_options(btcF_wallet PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_link_options(btcF_wallet PRIVATE "-Wl,-z,max-page-size=16384")
