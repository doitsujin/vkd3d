/*
 * Copyright 2016-2017 Józef Kucia for CodeWeavers
 * Copyright 2020-2021 Philip Rebohle for Valve Corporation
 * Copyright 2020-2021 Joshua Ashton for Valve Corporation
 * Copyright 2020-2021 Hans-Kristian Arntzen for Valve Corporation
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1301, USA
 */

#define VKD3D_DBG_CHANNEL VKD3D_DBG_CHANNEL_API
#include "d3d12_crosstest.h"
#include <float.h>

void test_clear_depth_stencil_view(void)
{
    static const float expected_values[] = {0.5f, 0.1f, 0.1f, 0.6, 1.0f, 0.5f};
    ID3D12GraphicsCommandList *command_list;
    D3D12_DEPTH_STENCIL_VIEW_DESC dsv_desc;
    ID3D12Resource *tmp_float, *tmp_uint;
    struct depth_stencil_resource ds;
    unsigned int dsv_increment_size;
    D3D12_CLEAR_VALUE clear_value;
    struct test_context_desc desc;
    struct test_context context;
    ID3D12CommandQueue *queue;
    ID3D12Device *device;
    unsigned int i;

    memset(&desc, 0, sizeof(desc));
    desc.no_render_target = true;
    if (!init_test_context(&context, &desc))
        return;
    device = context.device;
    command_list = context.list;
    queue = context.queue;

    dsv_increment_size = ID3D12Device_GetDescriptorHandleIncrementSize(device,
            D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
    trace("DSV descriptor handle increment size: %u.\n", dsv_increment_size);
    ok(dsv_increment_size, "Got unexpected increment size %#x.\n", dsv_increment_size);

    clear_value.Format = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
    clear_value.DepthStencil.Depth = 0.5f;
    clear_value.DepthStencil.Stencil = 0x3;
    init_depth_stencil(&ds, device, 32, 32, 1, 1, DXGI_FORMAT_D32_FLOAT_S8X24_UINT, 0, &clear_value);

    /* Tests that separate layout clear works correctly. */
    ID3D12GraphicsCommandList_ClearDepthStencilView(command_list, ds.dsv_handle,
            D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 0x3, 0, NULL);
    ID3D12GraphicsCommandList_ClearDepthStencilView(command_list, ds.dsv_handle,
            D3D12_CLEAR_FLAG_DEPTH, 0.75f, 0x7, 0, NULL);
    ID3D12GraphicsCommandList_ClearDepthStencilView(command_list, ds.dsv_handle,
            D3D12_CLEAR_FLAG_STENCIL, 0.75f, 0x7, 0, NULL);
    transition_resource_state(command_list, ds.texture,
            D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_COPY_SOURCE);
    tmp_float = create_default_texture2d(context.device, 32, 32, 1, 1, DXGI_FORMAT_R32_FLOAT,
            D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST);
    tmp_uint = create_default_texture2d(context.device, 32, 32, 1, 1, DXGI_FORMAT_R8_UINT,
            D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST);
    {
        D3D12_TEXTURE_COPY_LOCATION dst_location, src_location;
        D3D12_BOX src_box;

        dst_location.SubresourceIndex = 0;
        dst_location.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;

        src_location.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        src_location.pResource = ds.texture;

        src_box.left = 0;
        src_box.right = 32;
        src_box.top = 0;
        src_box.bottom = 32;
        src_box.front = 0;
        src_box.back = 1;
        dst_location.pResource = tmp_float;
        src_location.SubresourceIndex = 0;
        ID3D12GraphicsCommandList_CopyTextureRegion(context.list, &dst_location, 0, 0, 0, &src_location, &src_box);
        dst_location.pResource = tmp_uint;
        src_location.SubresourceIndex = 1;
        ID3D12GraphicsCommandList_CopyTextureRegion(context.list, &dst_location, 0, 0, 0, &src_location, &src_box);
    }
    transition_resource_state(command_list, tmp_float,
            D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition_resource_state(command_list, tmp_uint,
            D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
    check_sub_resource_float(tmp_float, 0, queue, command_list, 0.75f, 1);
    reset_command_list(command_list, context.allocator);
    check_sub_resource_uint8(tmp_uint, 0, queue, command_list, 0x7, 0);
    ID3D12Resource_Release(tmp_float);
    ID3D12Resource_Release(tmp_uint);

    destroy_depth_stencil(&ds);
    reset_command_list(command_list, context.allocator);
    clear_value.Format = DXGI_FORMAT_D32_FLOAT;
    init_depth_stencil(&ds, device, 32, 32, 6, 1, DXGI_FORMAT_D32_FLOAT, 0, &clear_value);

    ID3D12GraphicsCommandList_ClearDepthStencilView(command_list, ds.dsv_handle,
            D3D12_CLEAR_FLAG_DEPTH, expected_values[0], 0, 0, NULL);
    memset(&dsv_desc, 0, sizeof(dsv_desc));
    dsv_desc.Format = DXGI_FORMAT_D32_FLOAT;
    dsv_desc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
    dsv_desc.Texture2DArray.FirstArraySlice = 1;
    dsv_desc.Texture2DArray.ArraySize = 2;
    ID3D12Device_CreateDepthStencilView(device, ds.texture, &dsv_desc, ds.dsv_handle);
    ID3D12GraphicsCommandList_ClearDepthStencilView(command_list, ds.dsv_handle,
            D3D12_CLEAR_FLAG_DEPTH, expected_values[1], 0, 0, NULL);
    dsv_desc.Texture2DArray.FirstArraySlice = 3;
    dsv_desc.Texture2DArray.ArraySize = 1;
    ID3D12Device_CreateDepthStencilView(device, ds.texture, &dsv_desc, ds.dsv_handle);
    ID3D12GraphicsCommandList_ClearDepthStencilView(command_list, ds.dsv_handle,
            D3D12_CLEAR_FLAG_DEPTH, expected_values[3], 0, 0, NULL);
    dsv_desc.Texture2DArray.FirstArraySlice = 4;
    ID3D12Device_CreateDepthStencilView(device, ds.texture, &dsv_desc, ds.dsv_handle);
    ID3D12GraphicsCommandList_ClearDepthStencilView(command_list, ds.dsv_handle,
            D3D12_CLEAR_FLAG_DEPTH, expected_values[4], 0, 0, NULL);

    transition_resource_state(command_list, ds.texture,
            D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_COPY_SOURCE);
    for (i = 0; i < ARRAY_SIZE(expected_values); ++i)
    {
        check_sub_resource_float(ds.texture, i, queue, command_list, expected_values[i], 1);
        reset_command_list(command_list, context.allocator);
    }

    destroy_depth_stencil(&ds);
    destroy_test_context(&context);
}

void test_clear_render_target_view(void)
{
    static const unsigned int array_expected_colors[] = {0xff00ff00, 0xff0000ff, 0xffff0000};
    static const float array_colors[][4] =
    {
        {0.0f, 1.0f, 0.0f, 1.0f},
        {1.0f, 0.0f, 0.0f, 1.0f},
        {0.0f, 0.0f, 1.0f, 1.0f},
    };
    static const float negative_value[] = {1.0f, -1.0f, -0.5f, -2.0f};
    static const float color[] = {0.1f, 0.5f, 0.3f, 0.75f};
    static const float green[] = {0.0f, 1.0f, 0.0f, 1.0f};
    ID3D12GraphicsCommandList *command_list;
    D3D12_CPU_DESCRIPTOR_HANDLE rtv_handle;
    D3D12_RENDER_TARGET_VIEW_DESC rtv_desc;
    D3D12_HEAP_PROPERTIES heap_properties;
    D3D12_RESOURCE_DESC resource_desc;
    unsigned int rtv_increment_size;
    ID3D12DescriptorHeap *rtv_heap;
    D3D12_CLEAR_VALUE clear_value;
    struct test_context_desc desc;
    struct resource_readback rb;
    struct test_context context;
    ID3D12CommandQueue *queue;
    ID3D12Resource *resource;
    ID3D12Device *device;
    unsigned int i;
    D3D12_BOX box;
    HRESULT hr;

    static const struct
    {
        const float *color;
        DXGI_FORMAT format;
        uint32_t result;
    }
    r8g8b8a8[] =
    {
        {color,          DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, 0xbf95bc59},

        {green,          DXGI_FORMAT_R8G8B8A8_UNORM,      0xff00ff00},
        {color,          DXGI_FORMAT_R8G8B8A8_UNORM,      0xbf4c7f19},

        {green,          DXGI_FORMAT_R8G8B8A8_UINT,       0x01000100},
        {color,          DXGI_FORMAT_R8G8B8A8_UINT,       0x00000000},
        {negative_value, DXGI_FORMAT_R8G8B8A8_UINT,       0x00000001},

        {green,          DXGI_FORMAT_R8G8B8A8_SINT,       0x01000100},
        {color,          DXGI_FORMAT_R8G8B8A8_SINT,       0x00000000},
        {negative_value, DXGI_FORMAT_R8G8B8A8_SINT,       0xfe00ff01},
    };
    static const struct
    {
        const float *color;
        DXGI_FORMAT format;
        uint64_t result;
    }
    r16g16b16a16[] =
    {
        {green,          DXGI_FORMAT_R16G16B16A16_UNORM, 0xffff0000ffff0000},

        {green,          DXGI_FORMAT_R16G16B16A16_UINT,  0x0001000000010000},
        {color,          DXGI_FORMAT_R16G16B16A16_UINT,  0x0000000000000000},
        {negative_value, DXGI_FORMAT_R16G16B16A16_UINT,  0x0000000000000001},

        {green,          DXGI_FORMAT_R16G16B16A16_SINT,  0x0001000000010000},
        {color,          DXGI_FORMAT_R16G16B16A16_SINT,  0x0000000000000000},
        {negative_value, DXGI_FORMAT_R16G16B16A16_SINT,  0xfffe0000ffff0001},
    };

    STATIC_ASSERT(ARRAY_SIZE(array_colors) == ARRAY_SIZE(array_expected_colors));

    memset(&desc, 0, sizeof(desc));
    desc.no_render_target = true;
    if (!init_test_context(&context, &desc))
        return;
    device = context.device;
    command_list = context.list;
    queue = context.queue;

    rtv_heap = create_cpu_descriptor_heap(device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1);

    rtv_increment_size = ID3D12Device_GetDescriptorHandleIncrementSize(device,
            D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    trace("RTV descriptor handle increment size: %u.\n", rtv_increment_size);

    rtv_handle = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(rtv_heap);

    memset(&heap_properties, 0, sizeof(heap_properties));
    heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;
    resource_desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    resource_desc.Alignment = 0;
    resource_desc.Width = 32;
    resource_desc.Height = 32;
    resource_desc.DepthOrArraySize = 1;
    resource_desc.MipLevels = 1;
    resource_desc.Format = DXGI_FORMAT_R8G8B8A8_TYPELESS;
    resource_desc.SampleDesc.Count = 1;
    resource_desc.SampleDesc.Quality = 0;
    resource_desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    resource_desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    clear_value.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    clear_value.Color[0] = 1.0f;
    clear_value.Color[1] = 0.0f;
    clear_value.Color[2] = 0.0f;
    clear_value.Color[3] = 1.0f;
    hr = ID3D12Device_CreateCommittedResource(device,
            &heap_properties, D3D12_HEAP_FLAG_NONE, &resource_desc,
            D3D12_RESOURCE_STATE_RENDER_TARGET, &clear_value,
            &IID_ID3D12Resource, (void **)&resource);
    ok(hr == S_OK, "Failed to create texture, hr %#x.\n", (int)hr);

    memset(&rtv_desc, 0, sizeof(rtv_desc));
    rtv_desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;

    /* R8G8B8A8 */
    for (i = 0; i < ARRAY_SIZE(r8g8b8a8); ++i)
    {
        vkd3d_test_set_context("Test %u", i);

        rtv_desc.Format = r8g8b8a8[i].format;
        ID3D12Device_CreateRenderTargetView(device, resource, &rtv_desc, rtv_handle);

        ID3D12GraphicsCommandList_ClearRenderTargetView(command_list, rtv_handle, r8g8b8a8[i].color, 0, NULL);
        transition_resource_state(command_list, resource,
                D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
        check_sub_resource_uint(resource, 0, queue, command_list, r8g8b8a8[i].result, 2);

        reset_command_list(command_list, context.allocator);
        transition_resource_state(command_list, resource,
                D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    }
    vkd3d_test_set_context(NULL);

    /* R16G16B16A16 */
    hr = ID3D12GraphicsCommandList_Close(command_list);
    ok(hr == S_OK, "Failed to close command list, hr %#x.\n", (int)hr);
    reset_command_list(command_list, context.allocator);
    ID3D12Resource_Release(resource);
    resource_desc.Format = DXGI_FORMAT_R16G16B16A16_TYPELESS;
    hr = ID3D12Device_CreateCommittedResource(device,
            &heap_properties, D3D12_HEAP_FLAG_NONE, &resource_desc,
            D3D12_RESOURCE_STATE_RENDER_TARGET, NULL,
            &IID_ID3D12Resource, (void **)&resource);
    ok(hr == S_OK, "Failed to create texture, hr %#x.\n", (int)hr);

    for (i = 0; i < ARRAY_SIZE(r16g16b16a16); ++i)
    {
        vkd3d_test_set_context("Test %u", i);

        rtv_desc.Format = r16g16b16a16[i].format;
        ID3D12Device_CreateRenderTargetView(device, resource, &rtv_desc, rtv_handle);

        ID3D12GraphicsCommandList_ClearRenderTargetView(command_list, rtv_handle, r16g16b16a16[i].color, 0, NULL);
        transition_resource_state(command_list, resource,
                D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
        check_sub_resource_uint64(resource, 0, queue, command_list, r16g16b16a16[i].result, 0);

        reset_command_list(command_list, context.allocator);
        transition_resource_state(command_list, resource,
                D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    }
    vkd3d_test_set_context(NULL);

    /* 2D array texture */
    hr = ID3D12GraphicsCommandList_Close(command_list);
    ok(hr == S_OK, "Failed to close command list, hr %#x.\n", (int)hr);
    reset_command_list(command_list, context.allocator);
    ID3D12Resource_Release(resource);
    resource_desc.Format = DXGI_FORMAT_R8G8B8A8_TYPELESS;
    resource_desc.DepthOrArraySize = ARRAY_SIZE(array_colors);
    hr = ID3D12Device_CreateCommittedResource(device,
            &heap_properties, D3D12_HEAP_FLAG_NONE, &resource_desc,
            D3D12_RESOURCE_STATE_RENDER_TARGET, &clear_value,
            &IID_ID3D12Resource, (void **)&resource);
    ok(hr == S_OK, "Failed to create texture, hr %#x.\n", (int)hr);

    for (i = 0; i < ARRAY_SIZE(array_colors); ++i)
    {
        memset(&rtv_desc, 0, sizeof(rtv_desc));
        rtv_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        rtv_desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
        rtv_desc.Texture2DArray.FirstArraySlice = i;
        rtv_desc.Texture2DArray.ArraySize = 1;

        ID3D12Device_CreateRenderTargetView(device, resource, &rtv_desc, rtv_handle);
        ID3D12GraphicsCommandList_ClearRenderTargetView(command_list, rtv_handle, array_colors[i], 0, NULL);
    }

    transition_resource_state(command_list, resource,
            D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    for (i = 0; i < ARRAY_SIZE(array_expected_colors); ++i)
    {
        check_sub_resource_uint(resource, i, queue, command_list, array_expected_colors[i], 2);
        reset_command_list(command_list, context.allocator);
    }

    /* 2D multisample array texture */
    ID3D12Resource_Release(resource);
    resource_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    resource_desc.SampleDesc.Count = 4;
    hr = ID3D12Device_CreateCommittedResource(device,
            &heap_properties, D3D12_HEAP_FLAG_NONE, &resource_desc,
            D3D12_RESOURCE_STATE_RENDER_TARGET, &clear_value,
            &IID_ID3D12Resource, (void **)&resource);
    ok(hr == S_OK, "Failed to create texture, hr %#x.\n", (int)hr);

    for (i = 0; i < ARRAY_SIZE(array_colors); ++i)
    {
        memset(&rtv_desc, 0, sizeof(rtv_desc));
        rtv_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        rtv_desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMSARRAY;
        rtv_desc.Texture2DMSArray.FirstArraySlice = i;
        rtv_desc.Texture2DMSArray.ArraySize = 1;

        ID3D12Device_CreateRenderTargetView(device, resource, &rtv_desc, rtv_handle);
        ID3D12GraphicsCommandList_ClearRenderTargetView(command_list, rtv_handle, array_colors[i], 0, NULL);
    }

    transition_resource_state(command_list, resource,
            D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_RESOLVE_SOURCE);
    for (i = 0; i < ARRAY_SIZE(array_expected_colors); ++i)
    {
        check_sub_resource_uint(resource, i, queue, command_list, array_expected_colors[i], 2);
        reset_command_list(command_list, context.allocator);
    }

    /* 3D texture */
    ID3D12Resource_Release(resource);
    resource_desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE3D;
    resource_desc.DepthOrArraySize = 32;
    resource_desc.MipLevels = 1;
    resource_desc.SampleDesc.Count = 1;
    hr = ID3D12Device_CreateCommittedResource(device,
            &heap_properties, D3D12_HEAP_FLAG_NONE, &resource_desc,
            D3D12_RESOURCE_STATE_RENDER_TARGET, &clear_value,
            &IID_ID3D12Resource, (void **)&resource);
    ok(hr == S_OK, "Failed to create texture, hr %#x.\n", (int)hr);

    ID3D12Device_CreateRenderTargetView(device, resource, NULL, rtv_handle);

    ID3D12GraphicsCommandList_ClearRenderTargetView(command_list, rtv_handle, color, 0, NULL);
    transition_resource_state(command_list, resource,
            D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    check_sub_resource_uint(resource, 0, queue, command_list, 0xbf4c7f19, 2);

    memset(&rtv_desc, 0, sizeof(rtv_desc));
    rtv_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    rtv_desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE3D;
    rtv_desc.Texture3D.FirstWSlice = 2;
    rtv_desc.Texture3D.WSize = 2;
    ID3D12Device_CreateRenderTargetView(device, resource, &rtv_desc, rtv_handle);

    reset_command_list(command_list, context.allocator);
    transition_resource_state(command_list, resource,
            D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    ID3D12GraphicsCommandList_ClearRenderTargetView(command_list, rtv_handle, green, 0, NULL);
    transition_resource_state(command_list, resource,
            D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    get_texture_readback_with_command_list(resource, 0, &rb, queue, command_list);
    set_box(&box, 0, 0, 0, 32, 32, 2);
    check_readback_data_uint(&rb, &box, 0xbf4c7f19, 1);
    set_box(&box, 0, 0, 2, 32, 32, 4);
    check_readback_data_uint(&rb, &box, 0xff00ff00, 1);
    set_box(&box, 0, 0, 4, 32, 32, 32);
    check_readback_data_uint(&rb, &box, 0xbf4c7f19, 1);
    release_resource_readback(&rb);

    ID3D12Resource_Release(resource);
    ID3D12DescriptorHeap_Release(rtv_heap);
    destroy_test_context(&context);
}

void test_clear_view_extreme_values(bool uav)
{
    D3D12_CPU_DESCRIPTOR_HANDLE cpu_handle = {0};
    D3D12_GPU_DESCRIPTOR_HANDLE gpu_handle = {0};
    ID3D12DescriptorHeap *gpu_desc_heap = NULL;
    ID3D12DescriptorHeap *cpu_desc_heap = NULL;
    ID3D12GraphicsCommandList *command_list;
    struct test_context_desc desc;
    struct test_context context;
    ID3D12CommandQueue *queue;
    ID3D12Resource *resource;
    ID3D12Device *device;
    unsigned int i;

    /* NaN turns into NaN on clears. Skip testing it since there are multiple possible NaNs.
     * NVIDIA Windows is extremely broken. */
    const struct
    {
        float color[4];
        DXGI_FORMAT format;
        uint32_t result;
        bool is_bug_nv_windows;
    }
    tests[] =
    {
        {{FLT_MAX, -FLT_MAX}, DXGI_FORMAT_R16G16_FLOAT, 0xfbff7bff},
        {{INFINITY, -INFINITY}, DXGI_FORMAT_R16G16_FLOAT, 0xfc007c00},
        {{FLT_MAX, -FLT_MAX, FLT_MAX}, DXGI_FORMAT_R9G9B9E5_SHAREDEXP, (31u << 27) | 0x1ff | (0x1ff << 18)},
        {{INFINITY, -INFINITY}, DXGI_FORMAT_R9G9B9E5_SHAREDEXP, 0xf80001ff},
        {{FLT_MAX, -FLT_MAX, FLT_MAX}, DXGI_FORMAT_R11G11B10_FLOAT, 0xf7c007bf},
        {{INFINITY, -INFINITY, INFINITY /*NAN*/}, DXGI_FORMAT_R11G11B10_FLOAT, 0xf80007c0},

#define NUM_UAV_TESTS 6 /* ClearUAVFloat doesn't work on UINT views. */

        /* R32_UINT */
        {{16.0f * 1024.0f * 1024.0f + 2.0f}, DXGI_FORMAT_R32_UINT, 0x01000002},
        {{(float)(1ull << 32)}, DXGI_FORMAT_R32_UINT, 0xffffffff, true},
        {{FLT_MAX}, DXGI_FORMAT_R32_UINT, 0xffffffff, true},
        {{INFINITY}, DXGI_FORMAT_R32_UINT, 0xffffffff},
        {{NAN}, DXGI_FORMAT_R32_UINT, 0},

        /* R16_UINT */
        {{16.0f * 1024.0f * 1024.0f + 2.0f}, DXGI_FORMAT_R16G16_UINT, 0xffff},
        {{(float)(1ull << 32), -1000000.0f}, DXGI_FORMAT_R16G16_UINT, 0xffff, true},
        {{FLT_MAX, -FLT_MAX}, DXGI_FORMAT_R16G16_UINT, 0xffff, true},
        {{INFINITY, -INFINITY}, DXGI_FORMAT_R16G16_UINT, 0xffff},
        {{NAN}, DXGI_FORMAT_R16G16_UINT, 0},

        /* R8_UINT */
        {{16.0f * 1024.0f * 1024.0f + 2.0f}, DXGI_FORMAT_R8G8B8A8_UINT, 0xff},
        {{(float)(1ull << 32), -1000000.0f}, DXGI_FORMAT_R8G8B8A8_UINT, 0xff, true},
        {{FLT_MAX, -FLT_MAX, INFINITY, -INFINITY}, DXGI_FORMAT_R8G8B8A8_UINT, 0xff00ff, true},
        {{NAN}, DXGI_FORMAT_R8G8B8A8_UINT, 0},

        /* R32_SINT */
        {{-16.0f * 1024.0f * 1024.0f + -2.0f}, DXGI_FORMAT_R32_SINT, 0xfefffffe},
        {{FLT_MAX}, DXGI_FORMAT_R32_SINT, INT32_MAX, true},
        {{-FLT_MAX}, DXGI_FORMAT_R32_SINT, INT32_MIN},
        {{INFINITY}, DXGI_FORMAT_R32_SINT, INT32_MAX},
        {{-INFINITY}, DXGI_FORMAT_R32_SINT, INT32_MIN},
        {{NAN}, DXGI_FORMAT_R32_SINT, 0},

        /* R16_SINT */
        {{-16.0f * 1024.0f * 1024.0f + -2.0f}, DXGI_FORMAT_R16G16_SINT, 0x8000},
        {{FLT_MAX, -FLT_MAX}, DXGI_FORMAT_R16G16_SINT, 0x80007fff, true},
        {{INFINITY, -INFINITY}, DXGI_FORMAT_R16G16_SINT, 0x80007fff},
        {{NAN}, DXGI_FORMAT_R16G16_SINT, 0},

        /* R8_SINT */
        {{-16.0f * 1024.0f * 1024.0f + -2.0f}, DXGI_FORMAT_R8G8B8A8_SINT, 0x80},
        {{FLT_MAX, -FLT_MAX, INFINITY, -INFINITY}, DXGI_FORMAT_R8G8B8A8_SINT, 0x807f807f, true},
        {{NAN}, DXGI_FORMAT_R8G8B8A8_SINT, 0},

        /* NaN on UNORM formats */
        {{NAN, NAN, NAN, NAN}, DXGI_FORMAT_R8G8B8A8_UNORM, 0},
        {{NAN, NAN, NAN, NAN}, DXGI_FORMAT_R16G16_UNORM, 0},
        {{NAN, NAN, NAN, NAN}, DXGI_FORMAT_R8G8B8A8_SNORM, 0},
        {{NAN, NAN, NAN, NAN}, DXGI_FORMAT_R16G16_SNORM, 0},

#if 0
        {{NAN}, DXGI_FORMAT_R16G16_FLOAT, 0x7fff},
#endif
    };

    memset(&desc, 0, sizeof(desc));
    desc.no_render_target = true;
    if (!init_test_context(&context, &desc))
        return;
    device = context.device;
    command_list = context.list;
    queue = context.queue;

    if (uav)
    {
        gpu_desc_heap = create_gpu_descriptor_heap(device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 1);
        gpu_handle = ID3D12DescriptorHeap_GetGPUDescriptorHandleForHeapStart(gpu_desc_heap);
        cpu_desc_heap = create_cpu_descriptor_heap(device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 1);
        cpu_handle = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(cpu_desc_heap);
    }
    else
    {
        cpu_desc_heap = create_cpu_descriptor_heap(device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1);
        cpu_handle = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(cpu_desc_heap);
    }

    for (i = 0; i < (uav ? NUM_UAV_TESTS : ARRAY_SIZE(tests)); ++i)
    {
        D3D12_FEATURE_DATA_FORMAT_SUPPORT format_support = { tests[i].format };
        vkd3d_test_set_context("Test %u", i);

        if (FAILED(ID3D12Device_CheckFeatureSupport(context.device, D3D12_FEATURE_FORMAT_SUPPORT,
            &format_support, sizeof(format_support))))
            continue;

        if ((uav && (format_support.Support2 & D3D12_FORMAT_SUPPORT2_UAV_TYPED_STORE) == 0) ||
            (!uav && (format_support.Support1 & D3D12_FORMAT_SUPPORT1_RENDER_TARGET) == 0))
        {
            skip("Format #%x is unsupported, skipping.\n", tests[i].format);
            continue;
        }

        resource = create_default_texture2d(device, 64, 64, 1, 1, tests[i].format,
            uav ? D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS : D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET,
            uav ? D3D12_RESOURCE_STATE_UNORDERED_ACCESS : D3D12_RESOURCE_STATE_RENDER_TARGET);

        if (uav)
        {
            ID3D12Device_CreateUnorderedAccessView(device, resource, NULL, NULL,
                ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(cpu_desc_heap));
            ID3D12Device_CreateUnorderedAccessView(device, resource, NULL, NULL,
                ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(gpu_desc_heap));
            ID3D12GraphicsCommandList_ClearUnorderedAccessViewFloat(command_list, gpu_handle, cpu_handle, resource, tests[i].color, 0, NULL);
        }
        else
        {
            ID3D12Device_CreateRenderTargetView(device, resource, NULL, cpu_handle);
            ID3D12GraphicsCommandList_ClearRenderTargetView(command_list, cpu_handle, tests[i].color, 0, NULL);
        }
        transition_resource_state(command_list, resource,
                uav ? D3D12_RESOURCE_STATE_UNORDERED_ACCESS : D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
        bug_if(tests[i].is_bug_nv_windows && is_nvidia_windows_device(context.device))
            check_sub_resource_uint(resource, 0, queue, command_list, tests[i].result, 0);
        ID3D12Resource_Release(resource);
        reset_command_list(command_list, context.allocator);
    }

    vkd3d_test_set_context(NULL);
    if (uav)
        ID3D12DescriptorHeap_Release(gpu_desc_heap);
    ID3D12DescriptorHeap_Release(cpu_desc_heap);
    destroy_test_context(&context);
}

void test_clear_render_target_view_extreme_values(void)
{
    test_clear_view_extreme_values(false);
}

void test_clear_uav_extreme_values(void)
{
    test_clear_view_extreme_values(true);
}

void test_clear_unordered_access_view_buffer(void)
{
    D3D12_UNORDERED_ACCESS_VIEW_DESC uav_desc;
    ID3D12DescriptorHeap *cpu_heap, *gpu_heap;
    ID3D12GraphicsCommandList *command_list;
    struct test_context_desc desc;
    struct test_context context;
    struct resource_readback rb;
    ID3D12CommandQueue *queue;
    D3D12_HEAP_DESC heap_desc;
    ID3D12Resource *buffer;
    ID3D12Device *device;
    UINT clear_value[4];
    unsigned int i, j;
    ID3D12Heap *heap;
    D3D12_BOX box;
    HRESULT hr;

#define BUFFER_SIZE (1024 * 1024)
    static const struct
    {
        DXGI_FORMAT format;
        D3D12_BUFFER_UAV buffer_uav;
        unsigned int values[4];
        unsigned int expected;
        bool is_float;
    }
    tests[] =
    {
        {DXGI_FORMAT_R32_UINT, { 0, BUFFER_SIZE / sizeof(uint32_t),      0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0, 0, 0, 0}, 0},
        {DXGI_FORMAT_R32_UINT, {64, BUFFER_SIZE / sizeof(uint32_t) - 64, 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0, 0, 0, 0}, 0},
        {DXGI_FORMAT_R32_UINT, { 0, BUFFER_SIZE / sizeof(uint32_t),      0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {1, 0, 0, 0}, 1},
        {DXGI_FORMAT_R32_UINT, {64, BUFFER_SIZE / sizeof(uint32_t) - 64, 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {2, 0, 0, 0}, 2},
        {DXGI_FORMAT_R32_UINT, {64, BUFFER_SIZE / sizeof(uint32_t) - 64, 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {3, 0, 0, 0}, 3},
        {DXGI_FORMAT_R32_UINT, {64, BUFFER_SIZE / sizeof(uint32_t) - 64, 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {4, 2, 3, 4}, 4},
        {DXGI_FORMAT_R32_UINT, { 0, BUFFER_SIZE / sizeof(uint32_t) - 10, 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {5, 0, 0, 0}, 5},

        {DXGI_FORMAT_R32_TYPELESS, { 0, BUFFER_SIZE / sizeof(uint32_t),      0, 0, D3D12_BUFFER_UAV_FLAG_RAW},
                {0, 0, 0, 0}, 0},
        {DXGI_FORMAT_R32_TYPELESS, {64, BUFFER_SIZE / sizeof(uint32_t) - 64, 0, 0, D3D12_BUFFER_UAV_FLAG_RAW},
                {0, 0, 0, 0}, 0},
        {DXGI_FORMAT_R32_TYPELESS, { 0, BUFFER_SIZE / sizeof(uint32_t),      0, 0, D3D12_BUFFER_UAV_FLAG_RAW},
                {6, 0, 0, 0}, 6},
        {DXGI_FORMAT_R32_TYPELESS, {64, BUFFER_SIZE / sizeof(uint32_t) - 64, 0, 0, D3D12_BUFFER_UAV_FLAG_RAW},
                {7, 0, 0, 0}, 7},
        {DXGI_FORMAT_R32_TYPELESS, {64, BUFFER_SIZE / sizeof(uint32_t) - 64, 0, 0, D3D12_BUFFER_UAV_FLAG_RAW},
                {8, 0, 0, 0}, 8},
        {DXGI_FORMAT_R32_TYPELESS, {64, BUFFER_SIZE / sizeof(uint32_t) - 64, 0, 0, D3D12_BUFFER_UAV_FLAG_RAW},
                {9, 1, 1, 1}, 9},
        {DXGI_FORMAT_R32_TYPELESS, {64, BUFFER_SIZE / sizeof(uint32_t) - 64, 0, 0, D3D12_BUFFER_UAV_FLAG_RAW},
                {~0u, 0, 0, 0}, ~0u},
        {DXGI_FORMAT_R32_TYPELESS, { 0, BUFFER_SIZE / sizeof(uint32_t) - 10, 0, 0, D3D12_BUFFER_UAV_FLAG_RAW},
                {10, 0, 0, 0}, 10},
        {DXGI_FORMAT_R32_TYPELESS, { 0, BUFFER_SIZE / sizeof(uint32_t) - 9,  0, 0, D3D12_BUFFER_UAV_FLAG_RAW},
                {11, 0, 0, 0}, 11},

        {DXGI_FORMAT_R32_FLOAT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0, 0, 0, 0}, 0},
        {DXGI_FORMAT_R32_FLOAT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {1, 0, 0, 0}, 1},
        {DXGI_FORMAT_R32_FLOAT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x3f800000 /* 1.0f */, 0, 0, 0}, 0x3f800000 /* 1.0f */, true},

        {DXGI_FORMAT_R16G16_UINT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x1234, 0xabcd, 0, 0}, 0xabcd1234},
        {DXGI_FORMAT_R16G16_UINT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x10000, 0, 0, 0}, 0},
        {DXGI_FORMAT_R16G16B16A16_UINT, { 0, BUFFER_SIZE / sizeof(uint64_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x1234, 0x4567, 0x1234, 0x4567}, 0x45671234},

        {DXGI_FORMAT_R16G16_UNORM, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x1234, 0xabcd, 0, 0}, 0xabcd1234},
        {DXGI_FORMAT_R16G16_UNORM, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x3f000080 /* 0.50000762951f */, 0x3f800000 /* 1.0f */, 0, 0}, 0xffff8000, true},
        {DXGI_FORMAT_R16G16_UNORM, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x40000000 /* 2.0f */, 0 /* 0.0f */, 0, 0}, 0x0000ffff, true},
        {DXGI_FORMAT_R16G16_UNORM, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0xbf800000 /* -1.0f */, 0 /* 0.0f */, 0x3f000000 /* 1.0f */, 0x3f000000 /* 1.0f */}, 0, true},

        {DXGI_FORMAT_R16_FLOAT, { 0, BUFFER_SIZE / sizeof(uint16_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x1234, 0, 0, 0}, 0x12341234},
        {DXGI_FORMAT_R16G16_FLOAT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x1234, 0xabcd, 0, 0}, 0xabcd1234},
        {DXGI_FORMAT_R16G16_FLOAT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x3f000000 /* 0.5f */, 0x3f800000 /* 1.0f */, 0, 0}, 0x3c003800, true},
        {DXGI_FORMAT_R16G16B16A16_FLOAT, { 0, BUFFER_SIZE / sizeof(uint64_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x3f000000 /* 0.5f */, 0x3f800000 /* 1.0f */, 0x3f000000, 0x3f800000}, 0x3c003800, true},

        {DXGI_FORMAT_R8_UINT, { 0, BUFFER_SIZE / sizeof(uint8_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x11, 0x22, 0x33, 0x44}, 0x11111111},
        {DXGI_FORMAT_R8G8_UINT, { 0, BUFFER_SIZE / sizeof(uint16_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x11, 0x22, 0x33, 0x44}, 0x22112211},
        {DXGI_FORMAT_R8G8B8A8_UINT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x11, 0x22, 0x33, 0x44}, 0x44332211},
        {DXGI_FORMAT_R8G8B8A8_UINT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x100, 0, 0, 0}, 0},

        {DXGI_FORMAT_R11G11B10_FLOAT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0, 0, 0, 0}, 0},
        {DXGI_FORMAT_R11G11B10_FLOAT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x7ff, 0x7ff, 0x3ff, 0}, 0xffffffff},
        {DXGI_FORMAT_R11G11B10_FLOAT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x7ff, 0, 0x3ff, 0}, 0xffc007ff},
        {DXGI_FORMAT_R11G11B10_FLOAT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x3f000000 /* 0.5f */, 0x3f800000 /* 1.0f */, 0x40000000 /* 2.0f */, 0}, 0x801e0380, true},
        {DXGI_FORMAT_R11G11B10_FLOAT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x3f000000 /* 1.0f */, 0 /* 0.0f */, 0xbf800000 /* -1.0f */, 0x3f000000 /* 1.0f */},
                0x00000380, true},
        {DXGI_FORMAT_R10G10B10A2_UINT, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x1010, 0x1020, 0x1030, 0x41}, (0x30 << 20) | (0x20 << 10) | (0x10 << 0) | (0x1 << 30)},
        {DXGI_FORMAT_R10G10B10A2_UNORM, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x1010, 0x1020, 0x1030, 0x41}, (0x30u << 20) | (0x20u << 10) | (0x10u << 0) | (0x1u << 30)},
        {DXGI_FORMAT_R10G10B10A2_UNORM, { 0, BUFFER_SIZE / sizeof(uint32_t), 0, 0, D3D12_BUFFER_UAV_FLAG_NONE},
                {0x3f002008 /* 0.5004887585532747f */, 0x3f800000 /* 1.0f */, 0, 0x3f800000 /* 1.0f */},
                (0x3ffu << 10) | (0x200u << 0) | (0x3u << 30), true},
    };

    memset(&desc, 0, sizeof(desc));
    desc.no_render_target = true;
    if (!init_test_context(&context, &desc))
        return;
    device = context.device;
    command_list = context.list;
    queue = context.queue;

    cpu_heap = create_cpu_descriptor_heap(device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 2);
    gpu_heap = create_gpu_descriptor_heap(device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 2);

    heap_desc.SizeInBytes = 2 * BUFFER_SIZE;
    memset(&heap_desc.Properties, 0, sizeof(heap_desc.Properties));
    heap_desc.Properties.Type = D3D12_HEAP_TYPE_DEFAULT;
    heap_desc.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
    heap_desc.Flags = D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS;
    hr = ID3D12Device_CreateHeap(device, &heap_desc, &IID_ID3D12Heap, (void **)&heap);
    ok(hr == S_OK, "Failed to create heap, hr %#x.\n", (int)hr);

    for (i = 0; i < ARRAY_SIZE(tests); ++i)
    {
        vkd3d_test_set_context("Test %u", i);

        buffer = create_placed_buffer(device, heap, BUFFER_SIZE, BUFFER_SIZE,
                D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

        for (j = 0; j < ARRAY_SIZE(clear_value); ++j)
            clear_value[j] = tests[i].expected ? 0 : ~0u;

        memset(&uav_desc, 0, sizeof(uav_desc));
        uav_desc.Format = DXGI_FORMAT_R32_UINT;
        uav_desc.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
        uav_desc.Buffer.NumElements = BUFFER_SIZE / sizeof(uint32_t);
        ID3D12Device_CreateUnorderedAccessView(device, buffer, NULL, &uav_desc,
                get_cpu_descriptor_handle(&context, cpu_heap, 1));
        ID3D12Device_CreateUnorderedAccessView(device, buffer, NULL, &uav_desc,
                get_cpu_descriptor_handle(&context, gpu_heap, 1));

        uav_desc.Format = tests[i].format;
        uav_desc.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
        uav_desc.Buffer = tests[i].buffer_uav;
        ID3D12Device_CreateUnorderedAccessView(device, buffer, NULL, &uav_desc,
                get_cpu_descriptor_handle(&context, cpu_heap, 0));
        ID3D12Device_CreateUnorderedAccessView(device, buffer, NULL, &uav_desc,
                get_cpu_descriptor_handle(&context, gpu_heap, 0));

        ID3D12GraphicsCommandList_ClearUnorderedAccessViewUint(command_list,
                get_gpu_descriptor_handle(&context, gpu_heap, 1),
                get_cpu_descriptor_handle(&context, cpu_heap, 1),
                buffer, clear_value, 0, NULL);

        uav_barrier(command_list, buffer);

        if (tests[i].is_float)
            ID3D12GraphicsCommandList_ClearUnorderedAccessViewFloat(command_list,
                    get_gpu_descriptor_handle(&context, gpu_heap, 0),
                    get_cpu_descriptor_handle(&context, cpu_heap, 0),
                    buffer, (const float *)tests[i].values, 0, NULL);
        else
            ID3D12GraphicsCommandList_ClearUnorderedAccessViewUint(command_list,
                    get_gpu_descriptor_handle(&context, gpu_heap, 0),
                    get_cpu_descriptor_handle(&context, cpu_heap, 0),
                    buffer, tests[i].values, 0, NULL);

        set_box(&box, 0, 0, 0, 1, 1, 1);
        transition_resource_state(command_list, buffer,
                D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
        get_buffer_readback_with_command_list(buffer, DXGI_FORMAT_R32_TYPELESS, &rb, queue, command_list);
        box.left = 0;
        box.right = uav_desc.Buffer.FirstElement * format_size(uav_desc.Format) / sizeof(uint32_t);
        check_readback_data_uint(&rb, &box, clear_value[0], 0);
        box.left = uav_desc.Buffer.FirstElement * format_size(uav_desc.Format) / sizeof(uint32_t);
        box.right = (uav_desc.Buffer.FirstElement + uav_desc.Buffer.NumElements) * format_size(uav_desc.Format) / sizeof(uint32_t);
        check_readback_data_uint(&rb, &box, tests[i].expected, tests[i].is_float ? 1 : 0);
        box.left = (uav_desc.Buffer.FirstElement + uav_desc.Buffer.NumElements) * format_size(uav_desc.Format) / sizeof(uint32_t);
        box.right = BUFFER_SIZE / format_size(uav_desc.Format);
        check_readback_data_uint(&rb, &box, clear_value[0], 0);
        release_resource_readback(&rb);

        reset_command_list(command_list, context.allocator);
        ID3D12Resource_Release(buffer);
    }
    vkd3d_test_set_context(NULL);

    ID3D12DescriptorHeap_Release(cpu_heap);
    ID3D12DescriptorHeap_Release(gpu_heap);
    ID3D12Heap_Release(heap);
    destroy_test_context(&context);
#undef BUFFER_SIZE
}

void test_clear_unordered_access_view_image(void)
{
    D3D12_FEATURE_DATA_FORMAT_SUPPORT format_support;
    unsigned int expected_colour, actual_colour;
    D3D12_UNORDERED_ACCESS_VIEW_DESC uav_desc;
    ID3D12DescriptorHeap *cpu_heap, *gpu_heap;
    ID3D12GraphicsCommandList *command_list;
    unsigned int i, j, d, p, z, layer;
    D3D12_HEAP_PROPERTIES heap_properties;
    unsigned int image_size, image_depth;
    D3D12_RESOURCE_DESC resource_desc;
    struct test_context_desc desc;
    struct test_context context;
    struct resource_readback rb;
    ID3D12CommandQueue *queue;
    bool is_inside, success;
    ID3D12Resource *texture;
    ID3D12Device *device;
    UINT clear_value[4];
    HRESULT hr;
    int x, y;

#define IMAGE_SIZE 16u
    static const struct
    {
        DXGI_FORMAT format;
        unsigned int image_mips;
        unsigned int image_layers;
        unsigned int mip_level;
        unsigned int first_layer;
        unsigned int layer_count;
        unsigned int rect_count;
        RECT clear_rects[2];
        unsigned int values[4];
        unsigned int expected;
        bool is_float;
    }
    tests[] =
    {
        /* Test clearing a specific mip level. */
        {DXGI_FORMAT_R32_FLOAT,       2, 1, 0, 0, 1, 0, {{0}}, {1,          0, 0, 0}, 1},
        {DXGI_FORMAT_R32_FLOAT,       2, 1, 1, 0, 1, 0, {{0}}, {1,          0, 0, 0}, 1},
        {DXGI_FORMAT_R32_FLOAT,       2, 1, 0, 0, 1, 0, {{0}}, {0x3f000000, 0, 0, 0}, 0x3f000000, true},
        {DXGI_FORMAT_R32_FLOAT,       2, 1, 1, 0, 1, 0, {{0}}, {0x3f000000, 0, 0, 0}, 0x3f000000, true},
        /* Test clearing specific array layers. */
        {DXGI_FORMAT_R32_FLOAT,       1, IMAGE_SIZE, 0, 0, IMAGE_SIZE, 0, {{0}}, {1, 0, 0, 0}, 1},
        {DXGI_FORMAT_R32_FLOAT,       1, IMAGE_SIZE, 0, 3, 2,          0, {{0}}, {1, 0, 0, 0}, 1},
        {DXGI_FORMAT_R32_FLOAT,       1, IMAGE_SIZE, 0, 0, IMAGE_SIZE, 0, {{0}},
                {0x3f000000, 0, 0, 0}, 0x3f000000, true},
        {DXGI_FORMAT_R32_FLOAT,       1, IMAGE_SIZE, 0, 3, 2,          0, {{0}},
                {0x3f000000, 0, 0, 0}, 0x3f000000, true},
        /* Test a single clear rect. */
        {DXGI_FORMAT_R32_FLOAT,       1, 1, 0, 0, 1, 1, {{1, 2, IMAGE_SIZE - 4, IMAGE_SIZE - 2}},
                {1,          0, 0, 0}, 1},
        {DXGI_FORMAT_R32_FLOAT,       1, 1, 0, 0, 1, 1, {{1, 2, IMAGE_SIZE - 4, IMAGE_SIZE - 2}},
                {0x3f000000, 0, 0, 0}, 0x3f000000, true},
        /* Test multiple clear rects. */
        {DXGI_FORMAT_R32_FLOAT,       1, 1, 0, 0, 1, 2, {{1, 2, 3, 4}, {5, 6, 7, 8}},
                {1,          0, 0, 0}, 1},
        {DXGI_FORMAT_R32_FLOAT,       1, 1, 0, 0, 1, 2, {{1, 2, 3, 4}, {5, 6, 7, 8}},
                {0x3f000000, 0, 0, 0}, 0x3f000000, true},

        /* Test uint clears with formats. */
        {DXGI_FORMAT_R16G16_UINT,     1, 1, 0, 0, 1, 0, {{0}}, {1,       2, 3, 4}, 0x00020001},
        {DXGI_FORMAT_R16G16_UINT,     1, 1, 0, 0, 1, 0, {{0}}, {0x12345, 0, 0, 0}, 0x00002345},
        {DXGI_FORMAT_R16G16_UNORM,    1, 1, 0, 0, 1, 0, {{0}}, {1,       2, 3, 4}, 0x00020001},
        {DXGI_FORMAT_R16G16_FLOAT,    1, 1, 0, 0, 1, 0, {{0}}, {1,       2, 3, 4}, 0x00020001},
        {DXGI_FORMAT_R8G8B8A8_UINT,   1, 1, 0, 0, 1, 0, {{0}}, {1,       2, 3, 4}, 0x04030201},
        {DXGI_FORMAT_R8G8B8A8_UINT,   1, 1, 0, 0, 1, 0, {{0}}, {0x123,   0, 0, 0}, 0x00000023},
        {DXGI_FORMAT_R8G8B8A8_UNORM,  1, 1, 0, 0, 1, 0, {{0}}, {1,       2, 3, 4}, 0x04030201},
        {DXGI_FORMAT_R11G11B10_FLOAT, 1, 1, 0, 0, 1, 0, {{0}}, {0,       0, 0, 0}, 0x00000000},
        {DXGI_FORMAT_R11G11B10_FLOAT, 1, 1, 0, 0, 1, 0, {{0}}, {1,       2, 3, 4}, 0x00c01001},
        {DXGI_FORMAT_R9G9B9E5_SHAREDEXP, 1, 1, 0, 0, 1, 0, {{0}}, {1,    2, 3, 4}, 0x200c0401},
        /* Test float clears with formats. */
        {DXGI_FORMAT_R16G16_UNORM,    1, 1, 0, 0, 1, 0, {{0}},
                {0x3f000080 /* 0.5f + unorm16 epsilon */, 0x3f800000 /* 1.0f */, 0, 0}, 0xffff8000, true},
        {DXGI_FORMAT_R16G16_FLOAT,    1, 1, 0, 0, 1, 0, {{0}},
                {0x3f000080 /* 0.5f */, 0x3f800000 /* 1.0f */, 0, 0}, 0x3c003800, true},
        {DXGI_FORMAT_R8G8B8A8_UNORM,  1, 1, 0, 0, 1, 0, {{0}},
                {0x3f000080 /* 0.5f + epsilon */, 0x3f800000 /* 1.0f */, 0, 0}, 0x0000ff80, true},
        {DXGI_FORMAT_R8G8B8A8_UNORM,  1, 1, 0, 0, 1, 0, {{0}},
                {0, 0, 0x3f000080 /* 0.5f + epsilon */, 0x3f800000 /* 1.0f */}, 0xff800000, true},
        {DXGI_FORMAT_R11G11B10_FLOAT, 1, 1, 0, 0, 1, 0, {{0}},
                {0x3f000000 /* 1.0f */, 0 /* 0.0f */, 0xbf800000 /* -1.0f */, 0x3f000000 /* 1.0f */},
                0x00000380, true},
        {DXGI_FORMAT_B8G8R8A8_UNORM,  1, 1, 0, 0, 1, 0, {{0}},
                {0, 0, 0x3f000080 /* 0.5f + epsilon */, 0x3f800000 /* 1.0f */}, 0xff000080, true},
        {DXGI_FORMAT_B8G8R8A8_UNORM,  1, 1, 0, 0, 1, 0, {{0}}, {1, 2, 3, 4}, 0x04010203},
        {DXGI_FORMAT_A8_UNORM,        1, 1, 0, 0, 1, 0, {{0}}, {0, 0, 0, 0x3f000080 /* 0.5f + epsilon */}, 0x80, true},
        {DXGI_FORMAT_A8_UNORM,        1, 1, 0, 0, 1, 0, {{0}}, {1, 2, 3, 4}, 4},
    };

    static const struct
    {
        D3D12_RESOURCE_DIMENSION resource_dim;
        D3D12_UAV_DIMENSION view_dim;
        bool is_layered;
    }
    uav_dimensions[] =
    {
        {D3D12_RESOURCE_DIMENSION_TEXTURE2D, D3D12_UAV_DIMENSION_TEXTURE2D,      false},
        {D3D12_RESOURCE_DIMENSION_TEXTURE2D, D3D12_UAV_DIMENSION_TEXTURE2DARRAY, true },
        /* Expected behaviour with partial layer coverage is unclear. */
        {D3D12_RESOURCE_DIMENSION_TEXTURE3D, D3D12_UAV_DIMENSION_TEXTURE3D,      false},
    };

    memset(&desc, 0, sizeof(desc));
    desc.no_render_target = true;
    if (!init_test_context(&context, &desc))
        return;
    device = context.device;
    command_list = context.list;
    queue = context.queue;

    cpu_heap = create_cpu_descriptor_heap(device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 2);
    gpu_heap = create_gpu_descriptor_heap(device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 2);

    memset(&heap_properties, 0, sizeof(heap_properties));
    heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;

    for (d = 0; d < ARRAY_SIZE(uav_dimensions); ++d)
    {
        for (i = 0; i < ARRAY_SIZE(tests); ++i)
        {
            vkd3d_test_set_context("Dim %u, Test %u", d, i);

            if (tests[i].image_layers > 1 && !uav_dimensions[d].is_layered)
                continue;

            memset(&format_support, 0, sizeof(format_support));
            format_support.Format = tests[i].format;

            if (FAILED(hr = ID3D12Device_CheckFeatureSupport(device,
                    D3D12_FEATURE_FORMAT_SUPPORT, &format_support, sizeof(format_support))) ||
                    !(format_support.Support1 & D3D12_FORMAT_SUPPORT1_TYPED_UNORDERED_ACCESS_VIEW))
            {
                skip("Format %u not supported.\n", tests[i].format);
                continue;
            }

            resource_desc.Dimension = uav_dimensions[d].resource_dim;
            resource_desc.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
            resource_desc.Width = IMAGE_SIZE;
            resource_desc.Height = IMAGE_SIZE;
            if (uav_dimensions[d].resource_dim == D3D12_RESOURCE_DIMENSION_TEXTURE1D)
                resource_desc.Height = 1;
            resource_desc.DepthOrArraySize = tests[i].image_layers;
            resource_desc.MipLevels = tests[i].image_mips;
            resource_desc.Format = tests[i].format;
            resource_desc.SampleDesc.Count = 1;
            resource_desc.SampleDesc.Quality = 0;
            resource_desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
            resource_desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

            if (FAILED(hr = ID3D12Device_CreateCommittedResource(device, &heap_properties,
                    D3D12_HEAP_FLAG_NONE, &resource_desc, D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                    NULL, &IID_ID3D12Resource, (void **)&texture)))
            {
                skip("Failed to create texture, hr %#x.\n", (int)hr);
                continue;
            }

            uav_desc.Format = tests[i].format;
            uav_desc.ViewDimension = uav_dimensions[d].view_dim;

            for (j = 0; j < 2; ++j)
            {
                unsigned int first_layer = j ? 0 : tests[i].first_layer;
                unsigned int layer_count = j ? tests[i].image_layers : tests[i].layer_count;

                switch (uav_desc.ViewDimension)
                {
                    case D3D12_UAV_DIMENSION_TEXTURE1D:
                        uav_desc.Texture1D.MipSlice = tests[i].mip_level;
                        break;

                    case D3D12_UAV_DIMENSION_TEXTURE1DARRAY:
                        uav_desc.Texture1DArray.MipSlice = tests[i].mip_level;
                        uav_desc.Texture1DArray.FirstArraySlice = first_layer;
                        uav_desc.Texture1DArray.ArraySize = layer_count;
                        break;

                    case D3D12_UAV_DIMENSION_TEXTURE2D:
                        uav_desc.Texture2D.MipSlice = tests[i].mip_level;
                        uav_desc.Texture2D.PlaneSlice = 0;
                        break;

                    case D3D12_UAV_DIMENSION_TEXTURE2DARRAY:
                        uav_desc.Texture2DArray.MipSlice = tests[i].mip_level;
                        uav_desc.Texture2DArray.FirstArraySlice = first_layer;
                        uav_desc.Texture2DArray.ArraySize = layer_count;
                        uav_desc.Texture2DArray.PlaneSlice = 0;
                        break;

                    case D3D12_UAV_DIMENSION_TEXTURE3D:
                        uav_desc.Texture3D.MipSlice = tests[i].mip_level;
                        uav_desc.Texture3D.FirstWSlice = first_layer;
                        uav_desc.Texture3D.WSize = layer_count;
                        break;

                    default:
                        continue;
                }

                ID3D12Device_CreateUnorderedAccessView(device, texture, NULL,
                        &uav_desc, get_cpu_descriptor_handle(&context, cpu_heap, j));
                ID3D12Device_CreateUnorderedAccessView(device, texture, NULL,
                        &uav_desc, get_cpu_descriptor_handle(&context, gpu_heap, j));
            }

            for (j = 0; j < 4; ++j)
                clear_value[j] = tests[i].expected ? 0u : ~0u;

            ID3D12GraphicsCommandList_ClearUnorderedAccessViewUint(command_list,
                    get_gpu_descriptor_handle(&context, gpu_heap, 1),
                    get_cpu_descriptor_handle(&context, cpu_heap, 1),
                    texture, clear_value, 0, NULL);

            uav_barrier(command_list, texture);

            if (tests[i].is_float)
                ID3D12GraphicsCommandList_ClearUnorderedAccessViewFloat(command_list,
                        get_gpu_descriptor_handle(&context, gpu_heap, 0),
                        get_cpu_descriptor_handle(&context, cpu_heap, 0),
                        texture, (const float *)tests[i].values, tests[i].rect_count, tests[i].clear_rects);
            else
                ID3D12GraphicsCommandList_ClearUnorderedAccessViewUint(command_list,
                        get_gpu_descriptor_handle(&context, gpu_heap, 0),
                        get_cpu_descriptor_handle(&context, cpu_heap, 0),
                        texture, tests[i].values, tests[i].rect_count, tests[i].clear_rects);

            transition_resource_state(command_list, texture,
                    D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);

            image_depth = uav_dimensions[d].resource_dim == D3D12_RESOURCE_DIMENSION_TEXTURE3D
                    ? max(tests[i].image_layers >> tests[i].mip_level, 1u) : 1;
            image_size = max(IMAGE_SIZE >> tests[i].mip_level, 1u);

            for (layer = 0; layer < tests[i].image_layers / image_depth; ++layer)
            {
                get_texture_readback_with_command_list(texture,
                        tests[i].mip_level + (layer * tests[i].image_mips),
                        &rb, queue, command_list);

                for (p = 0; p < image_depth * image_size * image_size; ++p)
                {
                    x = p % image_size;
                    y = (p / image_size) % image_size;
                    z = p / (image_size * image_size);

                    is_inside = tests[i].rect_count == 0;

                    for (j = 0; j < tests[i].rect_count; ++j)
                    {
                        if (y >= tests[i].clear_rects[j].top && y < tests[i].clear_rects[j].bottom
                                && x >= tests[i].clear_rects[j].left && x < tests[i].clear_rects[j].right)
                        {
                            is_inside = true;
                            break;
                        }
                    }

                    if (uav_dimensions[d].resource_dim == D3D12_RESOURCE_DIMENSION_TEXTURE3D)
                        is_inside = is_inside && z >= tests[i].first_layer
                                && z < tests[i].first_layer + tests[i].layer_count;
                    else
                        is_inside = is_inside && layer >= tests[i].first_layer
                                && layer < tests[i].first_layer + tests[i].layer_count;

                    expected_colour = is_inside ? tests[i].expected : clear_value[0];
                    actual_colour = 0xdeadbeef;

                    switch (format_size(tests[i].format))
                    {
                        case 4: actual_colour = get_readback_uint(&rb, x, y, z); break;
                        case 2: actual_colour = get_readback_uint16(&rb, x, y); break;
                        case 1: actual_colour = get_readback_uint8(&rb, x, y); break;
                    }
                    success = compare_color(actual_colour, expected_colour, tests[i].is_float ? 1 : 0);

                    ok(success, "At layer %u, (%u,%u,%u), expected %#x, got %#x.\n",
                            layer, x, y, z, expected_colour, actual_colour);

                    if (!success)
                        break;
                }

                release_resource_readback(&rb);
                reset_command_list(command_list, context.allocator);
            }

            ID3D12Resource_Release(texture);
        }
    }

    ID3D12DescriptorHeap_Release(cpu_heap);
    ID3D12DescriptorHeap_Release(gpu_heap);
    destroy_test_context(&context);
#undef IMAGE_SIZE
}

void test_uav_clear_exhaustive_descriptors(void)
{
    /* Engineer the range so that we get to test clear_uav_with_copy. */
    const uint32_t SLOW_INDEX_LO = 32 * 1024 + 4000;
    const uint32_t SLOW_INDEX_HI = 32 * 1024 + 4200;
    struct resource_readback rb_rt;
    struct test_context context;
    struct resource_readback rb;
    ID3D12DescriptorHeap *gpu;
    ID3D12DescriptorHeap *cpu;
    ID3D12Resource *buffer;
    ID3D12Resource *tex_rt;
    ID3D12Resource *tex;
    unsigned int i, j;

    if (!init_compute_test_context(&context))
        return;

    /* See what happens if we try to stress implementations which have to deal with meta descriptors. */
    gpu = create_gpu_descriptor_heap(context.device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 1000000);
    cpu = create_cpu_descriptor_heap(context.device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 1000000);
    buffer = create_default_buffer(context.device, 1024 * 1024,
            D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    /* Pick a format that is deliberately hard to deal with w.r.t. NaN clears. */
    tex = create_default_texture2d(context.device, 64, 64, 1024, 1, DXGI_FORMAT_R16G16B16A16_FLOAT,
            D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    /* We don't end up with full uint MUTABLE on these resources. Need fallback clears most likely. */
    tex_rt = create_default_texture2d(context.device, 64, 64, 1024, 1, DXGI_FORMAT_R16G16B16A16_FLOAT,
            D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS |
            D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

    /* 64k descriptors. */
    for (j = 0; j < 64; j++)
    {
        for (i = 0; i < 1024; i++)
        {
            D3D12_UNORDERED_ACCESS_VIEW_DESC uav_desc;
            unsigned int heap_index;
            bool use_rtv_tex;
            memset(&uav_desc, 0, sizeof(uav_desc));

            uav_desc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
            uav_desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
            uav_desc.Texture2DArray.FirstArraySlice = i;
            uav_desc.Texture2DArray.ArraySize = 1;

            heap_index = i + 1024 * j;
            use_rtv_tex = heap_index >= SLOW_INDEX_LO && heap_index <= SLOW_INDEX_HI;

            ID3D12Device_CreateUnorderedAccessView(context.device, use_rtv_tex ? tex_rt : tex, NULL, &uav_desc,
                    get_cpu_descriptor_handle(&context, cpu, heap_index));
            ID3D12Device_CreateUnorderedAccessView(context.device, use_rtv_tex ? tex_rt : tex, NULL, &uav_desc,
                    get_cpu_descriptor_handle(&context, gpu, heap_index));
        }
    }

    /* Typed buffer desc. */
    for (i = 0; i < 64 * 1024; i++)
    {
        D3D12_UNORDERED_ACCESS_VIEW_DESC uav_desc;
        memset(&uav_desc, 0, sizeof(uav_desc));
        uav_desc.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
        uav_desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        uav_desc.Buffer.FirstElement = i;
        uav_desc.Buffer.NumElements = 1;

        ID3D12Device_CreateUnorderedAccessView(context.device, buffer, NULL, &uav_desc,
                get_cpu_descriptor_handle(&context, cpu, i + 64 * 1024));
        ID3D12Device_CreateUnorderedAccessView(context.device, buffer, NULL, &uav_desc,
                get_cpu_descriptor_handle(&context, gpu, i + 64 * 1024));
    }

    ID3D12GraphicsCommandList_SetDescriptorHeaps(context.list, 1, &gpu);

    /* ClearUAV with float. It should be possible to use the GPU descriptor as-is. */
    for (i = 0; i < 32 * 1024; i++)
    {
        const float values[4] = { (float)((i >> 0) & 0xff), (float)((i >> 8) & 0xff), 0.0f, 0.0f };
        D3D12_RECT rect;

        rect.left = 0;
        rect.right = 64;
        rect.top = i / 1024;
        rect.bottom = rect.top + 1;

        ID3D12GraphicsCommandList_ClearUnorderedAccessViewFloat(context.list,
                get_gpu_descriptor_handle(&context, gpu, i),
                get_cpu_descriptor_handle(&context, cpu, i), tex,
                values, 1, &rect);
    }

    /* ClearUAV with uint. It's unlikely driver can use the descriptor as-is. */
    for (i = 32 * 1024; i < 64 * 1024; i++)
    {
        uint32_t values[4] = { (i >> 0) & 0xff, (i >> 8) & 0xff, 0, 0 };
        bool use_rtv_tex;
        D3D12_RECT rect;

        rect.left = 0;
        rect.right = 64;
        rect.top = i / 1024;
        rect.bottom = rect.top + 1;

        if (rect.top == 63)
        {
            values[0] = 0xfffc;
            values[1] = 0xfffd;
            values[2] = 0xfffe;
            values[3] = 0xffff;
        }

        use_rtv_tex = i >= SLOW_INDEX_LO && i <= SLOW_INDEX_HI;

        ID3D12GraphicsCommandList_ClearUnorderedAccessViewUint(context.list,
                get_gpu_descriptor_handle(&context, gpu, i),
                get_cpu_descriptor_handle(&context, cpu, i), use_rtv_tex ? tex_rt : tex,
                values, 1, &rect);
    }

    /* ClearUAV with float. It should be possible to use the GPU descriptor as-is. */
    for (i = 0; i < 32 * 1024; i++)
    {
        const float values[4] = { (float)((i >> 0) & 0xff), (float)((i >> 8) & 0xff), 0.0f, 0.0f };
        D3D12_RECT rect;

        rect.left = 0;
        rect.right = 1;
        rect.top = 0;
        rect.bottom = 1;

        ID3D12GraphicsCommandList_ClearUnorderedAccessViewFloat(context.list,
                get_gpu_descriptor_handle(&context, gpu, i + 64 * 1024),
                get_cpu_descriptor_handle(&context, cpu, i + 64 * 1024), buffer,
                values, 1, &rect);
    }

    /* ClearUAV with uint. It's unlikely driver can use the descriptor as-is. */
    for (i = 32 * 1024; i < 64 * 1024; i++)
    {
        uint32_t values[4] = { (i >> 0) & 0xff, (i >> 8) & 0xff, 0, 0 };
        D3D12_RECT rect;

        rect.left = 0;
        rect.right = 1;
        rect.top = 0;
        rect.bottom = 1;

        if (i >= 48 * 1024)
        {
            values[0] = 0xfffc;
            values[1] = 0xfffd;
            values[2] = 0xfffe;
            values[3] = 0xffff;
        }

        ID3D12GraphicsCommandList_ClearUnorderedAccessViewUint(context.list,
                get_gpu_descriptor_handle(&context, gpu, i + 64 * 1024),
                get_cpu_descriptor_handle(&context, cpu, i + 64 * 1024), buffer,
                values, 1, &rect);
    }

    transition_resource_state(context.list, buffer,
            D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition_resource_state(context.list, tex,
            D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition_resource_state(context.list, tex_rt,
            D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);

    for (i = 0; i < 1024; i++)
    {
        bool use_rtv_tex;
        uint32_t y;
        get_texture_readback_with_command_list(tex, i, &rb, context.queue, context.list);
        reset_command_list(context.list, context.allocator);
        get_texture_readback_with_command_list(tex_rt, i, &rb_rt, context.queue, context.list);

        for (y = 0; y < 64; y++)
        {
            unsigned int descriptor_index;
            uint64_t expected;
            uint64_t value;

            descriptor_index = i + y * 1024;
            use_rtv_tex = descriptor_index >= SLOW_INDEX_LO && descriptor_index <= SLOW_INDEX_HI;

            if (descriptor_index < 32 * 1024)
            {
                expected = float_to_half((float)(descriptor_index & 0xff));
                expected |= float_to_half((float)(descriptor_index >> 8)) << 16;
            }
            else if (y != 63)
            {
                expected = descriptor_index & 0xff;
                expected |= (descriptor_index >> 8) << 16;
            }
            else
            {
                expected = 0xfffffffefffdfffc;
            }

            value = get_readback_uint64(use_rtv_tex ? &rb_rt : &rb, 0, y);
            ok(expected == value, "desc %u, line %u: Expected %"PRIx64", got %"PRIx64".\n",
                    i, y, expected, value);
        }

        release_resource_readback(&rb);
        release_resource_readback(&rb_rt);
        reset_command_list(context.list, context.allocator);
    }

    get_buffer_readback_with_command_list(buffer, DXGI_FORMAT_UNKNOWN, &rb, context.queue, context.list);

    /* Verify typed buffer UAV clears. */
    for (i = 0; i < 64 * 1024; i++)
    {
        uint32_t value0 = get_readback_uint(&rb, 2 * i + 0, 0, 0);
        uint32_t value1 = get_readback_uint(&rb, 2 * i + 1, 0, 0);

        if (i < 32 * 1024)
        {
            float expected_x, expected_y;
            float x, y;

            x = half_to_float(value0 & 0xffff);
            y = half_to_float(value0 >> 16);
            expected_x = (float)((i >> 0) & 0xff);
            expected_y = (float)((i >> 8) & 0xff);

            ok(x == expected_x && y == expected_y,
                    "%u: expected (%f, %f), got (%f, %f)\n",
                    i, expected_x, expected_y, x, y);
            ok(value1 == 0, "%u: Expected 0, got #%x.\n", i, value1);
        }
        else if (i < 48 * 1024)
        {
            uint32_t expected_x, expected_y;
            uint32_t x, y;

            x = value0 & 0xffff;
            y = value0 >> 16;
            expected_x = (i >> 0) & 0xff;
            expected_y = (i >> 8) & 0xff;

            ok(x == expected_x && y == expected_y,
                    "%u: expected (%u, %u), got (%u, %u)\n",
                    i, expected_x, expected_y, x, y);
            ok(value1 == 0, "%u: Expected 0, got #%x.\n", i, value1);
        }
        else
        {
            /* NaN pattern. */
            ok(value0 == 0xfffdfffc && value1 == 0xfffffffe,
                        "%u: Expected NaN pattern, got #%x, #%x\n",
                        i, value0, value1);
        }
    }

    release_resource_readback(&rb);
    ID3D12DescriptorHeap_Release(gpu);
    ID3D12DescriptorHeap_Release(cpu);
    ID3D12Resource_Release(buffer);
    ID3D12Resource_Release(tex);
    ID3D12Resource_Release(tex_rt);
    destroy_test_context(&context);
}

void test_clear_uav_mismatch_heap(void)
{
    struct test_context context;
    struct resource_readback rb;
    ID3D12DescriptorHeap *gpu;
    ID3D12DescriptorHeap *cpu;
    ID3D12Resource *resource;
    unsigned int i;

    if (!init_compute_test_context(&context))
        return;

    gpu = create_gpu_descriptor_heap(context.device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 1000000);
    cpu = create_cpu_descriptor_heap(context.device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 16);

    resource = create_default_texture2d(context.device, 64, 64, 16, 1,
            DXGI_FORMAT_R16G16B16A16_FLOAT, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,
            D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

    for (i = 0; i < 16; i++)
    {
        D3D12_UNORDERED_ACCESS_VIEW_DESC uav_desc;
        memset(&uav_desc, 0, sizeof(uav_desc));
        uav_desc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
        uav_desc.Texture2DArray.MipSlice = 0;
        uav_desc.Texture2DArray.FirstArraySlice = i;
        uav_desc.Texture2DArray.ArraySize = 1;

        ID3D12Device_CreateUnorderedAccessView(context.device, resource, NULL, &uav_desc,
            get_cpu_descriptor_handle(&context, gpu, i));
        ID3D12Device_CreateUnorderedAccessView(context.device, resource, NULL, &uav_desc,
            get_cpu_descriptor_handle(&context, cpu, i));
    }

    /* AMD behavior:
     * - The CPU descriptor seems to be the one that's always read.
         The GPU descriptor can be completely bogus and nothing changes. */

    /* WARP behavior:
     * - Reads the GPU descriptor as-is. Does not consider that a heap needs to be bound. */

    /* NVIDIA behavior:
     * - Same as AMD. CPU descriptor is the only one that matters. */

    /* Intel behavior:
     * - Same as AMD. CPU descriptor is the only one that matters. */

    /* What happens if we just don't bind the heap? Seems to just werk everywhere ... */

    for (i = 0; i < 16; i++)
    {
        float clear_value[4] = { i, i + 1, i + 2, i + 3 };
        ID3D12GraphicsCommandList_ClearUnorderedAccessViewFloat(context.list,
            get_gpu_descriptor_handle(&context, gpu, i ^ (use_warp_device ? 0 : 1)),
            get_cpu_descriptor_handle(&context, cpu, i ^ (use_warp_device ? 1 : 0)),
            resource, clear_value, 0, NULL);
    }

    transition_resource_state(context.list, resource, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);

    for (i = 0; i < 16; i++)
    {
        uint64_t expected, value;
        get_texture_readback_with_command_list(resource, i, &rb, context.queue, context.list);
        reset_command_list(context.list, context.allocator);

        expected =
            ((uint64_t)float_to_half(i + 0) << 0) |
            ((uint64_t)float_to_half(i + 1) << 16) |
            ((uint64_t)float_to_half(i + 2) << 32) |
            ((uint64_t)float_to_half(i + 3) << 48);
        value = get_readback_uint64(&rb, 0, 0);

        ok(expected == value, "%u: Expected %"PRIx64", got %"PRIx64"\n", i, expected, value);
        release_resource_readback(&rb);
    }

    ID3D12DescriptorHeap_Release(gpu);
    ID3D12DescriptorHeap_Release(cpu);
    ID3D12Resource_Release(resource);
    destroy_test_context(&context);
}

void test_deferred_clears(void)
{
    D3D12_CPU_DESCRIPTOR_HANDLE rtv_array, rtv_uint, rtv_base, dsv;
    D3D12_DESCRIPTOR_HEAP_DESC descriptor_heap_desc;
    D3D12_RESOURCE_ALLOCATION_INFO alloc_infos[2];
    D3D12_CPU_DESCRIPTOR_HANDLE rtv_desc_array[4];
    D3D12_FEATURE_DATA_D3D12_OPTIONS12 options12;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pso_desc;
    ID3D12DescriptorHeap *rtv_heap, *dsv_heap;
    D3D12_RENDER_TARGET_VIEW_DESC rtv_desc;
    D3D12_DEPTH_STENCIL_VIEW_DESC dsv_desc;
    D3D12_HEAP_PROPERTIES heap_properties;
    D3D12_TEXTURE_BARRIER texture_barrier;
    D3D12_RESOURCE_DESC resource_desc[2];
    D3D12_RESOURCE_DESC1 resource_desc1;
    ID3D12GraphicsCommandList7 *list7;
    D3D12_BARRIER_GROUP barrier_group;
    D3D12_RESOURCE_BARRIER barrier;
    struct test_context_desc desc;
    struct test_context context;
    ID3D12Resource *rt[6], *ds;
    D3D12_HEAP_DESC heap_desc;
    ID3D12Device10 *device10;
    ID3D12Heap *heap;
    unsigned int i;
    HRESULT hr;

#include "shaders/clear/headers/ps_deferred_clear.h"
#include "shaders/clear/headers/vs_deferred_clear.h"

    static const FLOAT clear_green[] = { 0.0f, 1.0f, 0.0f, 1.0f };
    static const FLOAT clear_red[] = { 1.0f, 0.0f, 0.0f, 1.0f };
    static const FLOAT clear_blue[] = { 0.0f, 0.0f, 1.0f, 1.0f };
    static const FLOAT clear_uint[] = { 63.0f, 127.0f, 191.0f, 255.0f };

    union
    {
        float f;
        uint32_t ui;
    } depth;

    memset(&desc, 0, sizeof(desc));
    desc.no_render_target = true;
    desc.no_pipeline = true;
    desc.no_root_signature = true;

    if (!init_test_context(&context, &desc))
        return;

    memset(&options12, 0, sizeof(options12));
    ID3D12Device_CheckFeatureSupport(context.device, D3D12_FEATURE_D3D12_OPTIONS12, &options12, sizeof(options12));

    context.viewport.TopLeftX = 0.0f;
    context.viewport.TopLeftY = 0.0f;
    context.viewport.Width = 16.0f;
    context.viewport.Height = 16.0f;
    context.viewport.MinDepth = 0.0f;
    context.viewport.MaxDepth = 1.0f;

    context.scissor_rect.left = 0u;
    context.scissor_rect.top = 0u;
    context.scissor_rect.right = 16u;
    context.scissor_rect.bottom = 16u;

    context.root_signature = create_32bit_constants_root_signature(context.device, 0, 1, D3D12_SHADER_VISIBILITY_VERTEX);

    init_pipeline_state_desc(&pso_desc, context.root_signature, DXGI_FORMAT_UNKNOWN,
            &vs_deferred_clear_dxbc, &ps_deferred_clear_dxbc, NULL);
    pso_desc.DSVFormat = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
    pso_desc.DepthStencilState.DepthEnable = TRUE;
    pso_desc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    pso_desc.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_EQUAL;
    pso_desc.DepthStencilState.StencilEnable = TRUE;
    pso_desc.DepthStencilState.FrontFace.StencilPassOp = D3D12_STENCIL_OP_KEEP;
    pso_desc.DepthStencilState.FrontFace.StencilFailOp = D3D12_STENCIL_OP_KEEP;
    pso_desc.DepthStencilState.FrontFace.StencilDepthFailOp = D3D12_STENCIL_OP_KEEP;
    pso_desc.DepthStencilState.FrontFace.StencilFunc = D3D12_COMPARISON_FUNC_EQUAL;
    pso_desc.DepthStencilState.BackFace = pso_desc.DepthStencilState.FrontFace;
    pso_desc.DepthStencilState.StencilReadMask = 0xffu;
    pso_desc.DepthStencilState.StencilWriteMask = 0u;
    pso_desc.NumRenderTargets = 4u;

    for (i = 0u; i < 4u; i++)
    {
        pso_desc.RTVFormats[i] = DXGI_FORMAT_R8G8B8A8_UNORM;
        pso_desc.BlendState.RenderTarget[i].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    }

    hr = ID3D12Device_CreateGraphicsPipelineState(context.device, &pso_desc,
            &IID_ID3D12PipelineState, (void **)&context.pipeline_state);
    ok(hr == S_OK, "Failed to create pipeline, hr %#x.\n", (int)hr);

    memset(&descriptor_heap_desc, 0u, sizeof(descriptor_heap_desc));
    descriptor_heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    descriptor_heap_desc.NumDescriptors = 2u;

    hr = ID3D12Device_CreateDescriptorHeap(context.device, &descriptor_heap_desc,
            &IID_ID3D12DescriptorHeap, (void**)&dsv_heap);
    ok(hr == S_OK, "Failed to create DSV heap, hr %#x.\n", (int)hr);

    descriptor_heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    descriptor_heap_desc.NumDescriptors = ARRAY_SIZE(rt) + 2u;

    hr = ID3D12Device_CreateDescriptorHeap(context.device, &descriptor_heap_desc,
            &IID_ID3D12DescriptorHeap, (void**)&rtv_heap);
    ok(hr == S_OK, "Failed to create RTV heap, hr %#x.\n", (int)hr);

    memset(&heap_properties, 0, sizeof(heap_properties));
    heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;

    memset(resource_desc, 0, sizeof(resource_desc));
    resource_desc[0].Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    resource_desc[0].Width = 16;
    resource_desc[0].Height = 16;
    resource_desc[0].DepthOrArraySize = 1u;
    resource_desc[0].MipLevels = 1u;
    resource_desc[0].SampleDesc.Count = 1u;
    resource_desc[0].Format = DXGI_FORMAT_R8G8B8A8_TYPELESS;
    resource_desc[0].Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    resource_desc[0].Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

    for (i = 0u; i < 4u; i++)
    {
        hr = ID3D12Device_CreateCommittedResource(context.device, &heap_properties,
                D3D12_HEAP_FLAG_NONE, &resource_desc[0], D3D12_RESOURCE_STATE_RENDER_TARGET, NULL,
                &IID_ID3D12Resource, (void**)&rt[i]);
        ok(hr == S_OK, "Failed to create resource, hr %#x.\n", (int)hr);
    }

    /* Image with mismatched size */
    resource_desc[0].Width = 8;
    resource_desc[0].Height = 8;

    hr = ID3D12Device_CreateCommittedResource(context.device, &heap_properties,
            D3D12_HEAP_FLAG_NONE, &resource_desc[0], D3D12_RESOURCE_STATE_RENDER_TARGET, NULL,
            &IID_ID3D12Resource, (void**)&rt[4]);
    ok(hr == S_OK, "Failed to create resource, hr %#x.\n", (int)hr);

    /* Image with multiple layers */
    resource_desc[0].Width = 16;
    resource_desc[0].Height = 16;
    resource_desc[0].DepthOrArraySize = 4u;

    hr = ID3D12Device_CreateCommittedResource(context.device, &heap_properties,
            D3D12_HEAP_FLAG_NONE, &resource_desc[0], D3D12_RESOURCE_STATE_RENDER_TARGET, NULL,
            &IID_ID3D12Resource, (void**)&rt[5]);
    ok(hr == S_OK, "Failed to create resource, hr %#x.\n", (int)hr);

    for (i = 0u; i < ARRAY_SIZE(rt); i++)
    {
        memset(&rtv_desc, 0, sizeof(rtv_desc));
        rtv_desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
        rtv_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        rtv_desc.Texture2DArray.ArraySize = 1u;

        ID3D12Device_CreateRenderTargetView(context.device, rt[i], &rtv_desc,
            get_cpu_rtv_handle(&context, rtv_heap, i));
    }

    rtv_base = get_cpu_rtv_handle(&context, rtv_heap, 0u);
    rtv_array = get_cpu_rtv_handle(&context, rtv_heap, ARRAY_SIZE(rt));

    memset(&rtv_desc, 0, sizeof(rtv_desc));
    rtv_desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
    rtv_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    rtv_desc.Texture2DArray.ArraySize = 4u;

    ID3D12Device_CreateRenderTargetView(context.device, rt[5], &rtv_desc, rtv_array);

    rtv_uint = get_cpu_rtv_handle(&context, rtv_heap, ARRAY_SIZE(rt) + 1u);

    memset(&rtv_desc, 0, sizeof(rtv_desc));
    rtv_desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
    rtv_desc.Format = DXGI_FORMAT_R8G8B8A8_UINT;
    rtv_desc.Texture2DArray.ArraySize = 1u;

    ID3D12Device_CreateRenderTargetView(context.device, rt[0], &rtv_desc, rtv_uint);

    /* Depth-stencil image */
    resource_desc[0].DepthOrArraySize = 1u;
    resource_desc[0].Format = DXGI_FORMAT_R32G8X24_TYPELESS;
    resource_desc[0].Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

    hr = ID3D12Device_CreateCommittedResource(context.device, &heap_properties,
            D3D12_HEAP_FLAG_NONE, &resource_desc[0], D3D12_RESOURCE_STATE_DEPTH_WRITE, NULL,
            &IID_ID3D12Resource, (void**)&ds);
    ok(hr == S_OK, "Failed to create resource, hr %#x.\n", (int)hr);

    dsv = get_cpu_dsv_handle(&context, dsv_heap, 0u);

    memset(&dsv_desc, 0, sizeof(dsv_desc));
    dsv_desc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
    dsv_desc.Format = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
    dsv_desc.Texture2DArray.ArraySize = 1u;

    ID3D12Device_CreateDepthStencilView(context.device, ds, &dsv_desc,
                get_cpu_dsv_handle(&context, dsv_heap, 0u));

    dsv_desc.Flags = D3D12_DSV_FLAG_READ_ONLY_DEPTH | D3D12_DSV_FLAG_READ_ONLY_STENCIL;
    ID3D12Device_CreateDepthStencilView(context.device, ds, &dsv_desc,
                get_cpu_dsv_handle(&context, dsv_heap, 1u));

    /* Test plain clear / discard into draw both before and after OMSetRenderTargets */
    ID3D12GraphicsCommandList_DiscardResource(context.list, rt[2], NULL);
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list,
        get_cpu_rtv_handle(&context, rtv_heap, 0u), clear_green, 0, NULL);
    ID3D12GraphicsCommandList_ClearDepthStencilView(context.list, dsv,
        D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0x80, 0, NULL);
    ID3D12GraphicsCommandList_OMSetRenderTargets(context.list, 4u, &rtv_base, true, &dsv);
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list,
        get_cpu_rtv_handle(&context, rtv_heap, 1u), clear_red, 0, NULL);
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list,
        get_cpu_rtv_handle(&context, rtv_heap, 3u), clear_blue, 0, NULL);

    memset(&depth, 0, sizeof(depth));

    ID3D12GraphicsCommandList_RSSetViewports(context.list, 1, &context.viewport);
    ID3D12GraphicsCommandList_RSSetScissorRects(context.list, 1, &context.scissor_rect);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(context.list, context.root_signature);
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstant(context.list, 0u, depth.ui, 0u);
    ID3D12GraphicsCommandList_SetPipelineState(context.list, context.pipeline_state);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(context.list, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList_OMSetStencilRef(context.list, 0u);
    ID3D12GraphicsCommandList_DrawInstanced(context.list, 3, 1, 0, 0);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition_resource_state(context.list, rt[1], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition_resource_state(context.list, rt[3], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_COPY_SOURCE);

    check_sub_resource_uint(rt[0], 0, context.queue, context.list, 0xff00ff00u, 0u);
    reset_command_list(context.list, context.allocator);
    check_sub_resource_uint(rt[1], 0, context.queue, context.list, 0xff0000ffu, 0u);
    reset_command_list(context.list, context.allocator);
    check_sub_resource_uint(rt[3], 0, context.queue, context.list, 0xffff0000u, 0u);
    reset_command_list(context.list, context.allocator);
    check_sub_resource_float(ds, 0, context.queue, context.list, 1.0f, 0.0f);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    transition_resource_state(context.list, rt[1], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    transition_resource_state(context.list, rt[3], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_DEPTH_WRITE);

    /* Test clear into barrier */
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list,
        get_cpu_rtv_handle(&context, rtv_heap, 0u), clear_red, 0, NULL);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    check_sub_resource_uint(rt[0], 0, context.queue, context.list, 0xff0000ffu, 0u);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    /* Test duplicate clears */
    ID3D12GraphicsCommandList_OMSetRenderTargets(context.list, 4u, &rtv_base, true, &dsv);
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list,
        get_cpu_rtv_handle(&context, rtv_heap, 0u), clear_blue, 0, NULL);
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list,
        get_cpu_rtv_handle(&context, rtv_heap, 0u), clear_red, 0, NULL);

    ID3D12GraphicsCommandList_RSSetViewports(context.list, 1, &context.viewport);
    ID3D12GraphicsCommandList_RSSetScissorRects(context.list, 1, &context.scissor_rect);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(context.list, context.root_signature);
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstant(context.list, 0u, depth.ui, 0u);
    ID3D12GraphicsCommandList_SetPipelineState(context.list, context.pipeline_state);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(context.list, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList_OMSetStencilRef(context.list, 0u);
    ID3D12GraphicsCommandList_DrawInstanced(context.list, 3, 1, 0, 0);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    check_sub_resource_uint(rt[0], 0, context.queue, context.list, 0xff0000ffu, 0u);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    /* Test DSV clear with read-only view */
    dsv = get_cpu_dsv_handle(&context, dsv_heap, 1u);

    ID3D12GraphicsCommandList_ClearDepthStencilView(context.list, dsv,
        D3D12_CLEAR_FLAG_STENCIL, 0.0f, 0x96, 0, NULL);

    depth.f = 1.0f;

    ID3D12GraphicsCommandList_OMSetRenderTargets(context.list, 4u, &rtv_base, true, &dsv);
    ID3D12GraphicsCommandList_RSSetViewports(context.list, 1, &context.viewport);
    ID3D12GraphicsCommandList_RSSetScissorRects(context.list, 1, &context.scissor_rect);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(context.list, context.root_signature);
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstant(context.list, 0u, depth.ui, 0u);
    ID3D12GraphicsCommandList_SetPipelineState(context.list, context.pipeline_state);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(context.list, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList_OMSetStencilRef(context.list, 0x96u);
    ID3D12GraphicsCommandList_DrawInstanced(context.list, 3, 1, 0, 0);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    bug_if(is_amd_vulkan_device(context.device) && !is_radv_device(context.device))
    check_sub_resource_uint(rt[0], 0, context.queue, context.list, 0xffff00ffu, 0u);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    dsv = get_cpu_dsv_handle(&context, dsv_heap, 0u);

    /* Test clear with different format */
    ID3D12GraphicsCommandList_OMSetRenderTargets(context.list, 4u, &rtv_base, true, &dsv);
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, rtv_uint, clear_uint, 0, NULL);

    ID3D12GraphicsCommandList_RSSetViewports(context.list, 1, &context.viewport);
    ID3D12GraphicsCommandList_RSSetScissorRects(context.list, 1, &context.scissor_rect);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(context.list, context.root_signature);
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstant(context.list, 0u, depth.ui, 0u);
    ID3D12GraphicsCommandList_SetPipelineState(context.list, context.pipeline_state);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(context.list, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList_OMSetStencilRef(context.list, 0u);
    ID3D12GraphicsCommandList_DrawInstanced(context.list, 3, 1, 0, 0);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    check_sub_resource_uint(rt[0], 0, context.queue, context.list, 0xffbf7f3f, 0u);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    /* Test separate aspect clears */
    ID3D12GraphicsCommandList_OMSetRenderTargets(context.list, 4u, &rtv_base, true, &dsv);
    ID3D12GraphicsCommandList_ClearDepthStencilView(context.list, dsv,
        D3D12_CLEAR_FLAG_DEPTH, 0.5f, 0xff, 0, NULL);
    ID3D12GraphicsCommandList_ClearDepthStencilView(context.list, dsv,
        D3D12_CLEAR_FLAG_STENCIL, 0.0f, 0x40, 0, NULL);
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list,
        get_cpu_rtv_handle(&context, rtv_heap, 0u), clear_red, 0, NULL);

    depth.f = 0.5f;

    ID3D12GraphicsCommandList_RSSetViewports(context.list, 1, &context.viewport);
    ID3D12GraphicsCommandList_RSSetScissorRects(context.list, 1, &context.scissor_rect);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(context.list, context.root_signature);
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstant(context.list, 0u, depth.ui, 0u);
    ID3D12GraphicsCommandList_SetPipelineState(context.list, context.pipeline_state);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(context.list, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList_OMSetStencilRef(context.list, 0x40u);
    ID3D12GraphicsCommandList_DrawInstanced(context.list, 3, 1, 0, 0);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    check_sub_resource_uint(rt[0], 0, context.queue, context.list, 0xffff00ffu, 0u);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    /* Test depth-only clear for depth-stencil image */
    ID3D12GraphicsCommandList_OMSetRenderTargets(context.list, 4u, &rtv_base, true, &dsv);
    ID3D12GraphicsCommandList_ClearDepthStencilView(context.list, dsv,
        D3D12_CLEAR_FLAG_DEPTH, 0.25f, 0xff, 0, NULL);
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list,
        get_cpu_rtv_handle(&context, rtv_heap, 0u), clear_red, 0, NULL);

    depth.f = 0.25f;

    ID3D12GraphicsCommandList_RSSetViewports(context.list, 1, &context.viewport);
    ID3D12GraphicsCommandList_RSSetScissorRects(context.list, 1, &context.scissor_rect);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(context.list, context.root_signature);
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstant(context.list, 0u, depth.ui, 0u);
    ID3D12GraphicsCommandList_SetPipelineState(context.list, context.pipeline_state);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(context.list, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList_OMSetStencilRef(context.list, 0x40u);
    ID3D12GraphicsCommandList_DrawInstanced(context.list, 3, 1, 0, 0);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    check_sub_resource_uint(rt[0], 0, context.queue, context.list, 0xffff00ffu, 0u);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    /* Test clear with mismatching size */
    rtv_base = get_cpu_rtv_handle(&context, rtv_heap, 2u);

    ID3D12GraphicsCommandList_OMSetRenderTargets(context.list, 4u, &rtv_base, true, &dsv);
    ID3D12GraphicsCommandList_ClearDepthStencilView(context.list, dsv,
        D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.0f, 0x0, 0, NULL);
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, rtv_base, clear_green, 0, NULL);

    depth.f = 1.0f;

    ID3D12GraphicsCommandList_RSSetViewports(context.list, 1, &context.viewport);
    ID3D12GraphicsCommandList_RSSetScissorRects(context.list, 1, &context.scissor_rect);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(context.list, context.root_signature);
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstant(context.list, 0u, depth.ui, 0u);
    ID3D12GraphicsCommandList_SetPipelineState(context.list, context.pipeline_state);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(context.list, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList_OMSetStencilRef(context.list, 0xffu);
    ID3D12GraphicsCommandList_DrawInstanced(context.list, 3, 1, 0, 0);

    transition_resource_state(context.list, rt[2], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    check_sub_resource_uint(rt[2], 0, context.queue, context.list, 0xff00ff00u, 0u);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, rt[2], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    /* Test overlapping clears with different views */
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, get_cpu_rtv_handle(&context, rtv_heap, 5u), clear_blue, 0, NULL);
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, rtv_array, clear_red, 0, NULL);

    transition_resource_state(context.list, rt[5], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    for (i = 0u; i < 4u; i++)
    {
        check_sub_resource_uint(rt[5], i, context.queue, context.list, 0xff0000ffu, 0u);
        reset_command_list(context.list, context.allocator);
    }

    transition_resource_state(context.list, rt[5], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    /* Test overlap with draw */
    for (i = 0; i < 3; i++)
        rtv_desc_array[i] = get_cpu_rtv_handle(&context, rtv_heap, i);

    rtv_desc_array[3u] = get_cpu_rtv_handle(&context, rtv_heap, 5u);

    ID3D12GraphicsCommandList_OMSetRenderTargets(context.list, 4u, rtv_desc_array, false, &dsv);
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, get_cpu_rtv_handle(&context, rtv_heap, 5u), clear_green, 0, NULL);
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, rtv_array, clear_blue, 0, NULL);
    ID3D12GraphicsCommandList_ClearDepthStencilView(context.list, dsv,
        D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.0f, 0u, 0, NULL);

    depth.f = 0.0f;

    ID3D12GraphicsCommandList_RSSetViewports(context.list, 1, &context.viewport);
    ID3D12GraphicsCommandList_RSSetScissorRects(context.list, 1, &context.scissor_rect);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(context.list, context.root_signature);
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstant(context.list, 0u, depth.ui, 0u);
    ID3D12GraphicsCommandList_SetPipelineState(context.list, context.pipeline_state);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(context.list, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList_OMSetStencilRef(context.list, 0u);
    ID3D12GraphicsCommandList_DrawInstanced(context.list, 3, 1, 0, 0);

    transition_resource_state(context.list, rt[5], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    for (i = 0u; i < 4u; i++)
    {
        check_sub_resource_uint(rt[5], i, context.queue, context.list, i ? 0xffff0000u : 0xffff00ffu, 0u);
        reset_command_list(context.list, context.allocator);
    }

    transition_resource_state(context.list, rt[5], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    /* Test clear with overlap inside render pass */
    ID3D12GraphicsCommandList_OMSetRenderTargets(context.list, 4u, rtv_desc_array, false, &dsv);
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, get_cpu_rtv_handle(&context, rtv_heap, 5u), clear_blue, 0, NULL);
    ID3D12GraphicsCommandList_ClearDepthStencilView(context.list, dsv,
        D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.0f, 0u, 0, NULL);

    depth.f = 0.0f;

    ID3D12GraphicsCommandList_RSSetViewports(context.list, 1, &context.viewport);
    ID3D12GraphicsCommandList_RSSetScissorRects(context.list, 1, &context.scissor_rect);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(context.list, context.root_signature);
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstant(context.list, 0u, depth.ui, 0u);
    ID3D12GraphicsCommandList_SetPipelineState(context.list, context.pipeline_state);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(context.list, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList_OMSetStencilRef(context.list, 0xffu);
    ID3D12GraphicsCommandList_DrawInstanced(context.list, 3, 1, 0, 0);

    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, rtv_array, clear_red, 0, NULL);
    ID3D12GraphicsCommandList_OMSetStencilRef(context.list, 0x0u);
    ID3D12GraphicsCommandList_DrawInstanced(context.list, 3, 1, 0, 0);

    transition_resource_state(context.list, rt[5], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    for (i = 0u; i < 4u; i++)
    {
        check_sub_resource_uint(rt[5], i, context.queue, context.list, i ? 0xff0000ffu : 0xffff00ffu, 0u);
        reset_command_list(context.list, context.allocator);
    }

    for (i = 0u; i < ARRAY_SIZE(rt); i++)
        ID3D12Resource_Release(rt[i]);

    ID3D12Resource_Release(ds);

    /* Ensure that aliasing barriers also flush clears */
    memset(&resource_desc, 0, sizeof(resource_desc));
    resource_desc[0].Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    resource_desc[0].Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
    resource_desc[0].Width = 64;
    resource_desc[0].Height = 64;
    resource_desc[0].DepthOrArraySize = 1u;
    resource_desc[0].MipLevels = 1u;
    resource_desc[0].SampleDesc.Count = 1u;
    resource_desc[0].Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    resource_desc[0].Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    resource_desc[0].Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

    resource_desc[1].Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    resource_desc[1].Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
    resource_desc[1].Width = 64;
    resource_desc[1].Height = 64;
    resource_desc[1].DepthOrArraySize = 1u;
    resource_desc[1].MipLevels = 1u;
    resource_desc[1].SampleDesc.Count = 1u;
    resource_desc[1].Format = DXGI_FORMAT_R32_UINT;
    resource_desc[1].Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    resource_desc[1].Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

    alloc_infos[0] = ID3D12Device_GetResourceAllocationInfo(context.device, 0u, 1u, &resource_desc[0]);
    alloc_infos[1] = ID3D12Device_GetResourceAllocationInfo(context.device, 0u, 1u, &resource_desc[1]);

    memset(&heap_desc, 0, sizeof(heap_desc));
    heap_desc.Properties.Type = D3D12_HEAP_TYPE_DEFAULT;
    heap_desc.SizeInBytes = max(alloc_infos[0].SizeInBytes, alloc_infos[1].SizeInBytes);
    heap_desc.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;

    hr = ID3D12Device_CreateHeap(context.device, &heap_desc, &IID_ID3D12Heap, (void**)&heap);
    ok(hr == S_OK, "Failed to create heap, hr %#x.\n", (int)hr);

    for (i = 0u; i < 2u; i++)
    {
        hr = ID3D12Device_CreatePlacedResource(context.device, heap, 0, &resource_desc[i],
            D3D12_RESOURCE_STATE_RENDER_TARGET, NULL, &IID_ID3D12Resource, (void**)&rt[i]);
        ok(hr == S_OK, "Failed to create resource, hr %#x.\n", (int)hr);

        memset(&rtv_desc, 0, sizeof(rtv_desc));
        rtv_desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
        rtv_desc.Format = resource_desc[i].Format;

        ID3D12Device_CreateRenderTargetView(context.device, rt[i], &rtv_desc, get_cpu_rtv_handle(&context, rtv_heap, i));
    }

    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, get_cpu_rtv_handle(&context, rtv_heap, 1), clear_red, 0, NULL);

    memset(&barrier, 0, sizeof(barrier));
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_ALIASING;
    barrier.Aliasing.pResourceBefore = rt[1];
    barrier.Aliasing.pResourceAfter = rt[0];
    ID3D12GraphicsCommandList_ResourceBarrier(context.list, 1u, &barrier);

    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, get_cpu_rtv_handle(&context, rtv_heap, 0), clear_green, 0, NULL);
    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    check_sub_resource_uint(rt[0], 0, context.queue, context.list, 0xff00ff00u, 0u);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    /* Test global aliasing barrier */
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, get_cpu_rtv_handle(&context, rtv_heap, 0), clear_red, 0, NULL);

    memset(&barrier, 0, sizeof(barrier));
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_ALIASING;
    ID3D12GraphicsCommandList_ResourceBarrier(context.list, 1u, &barrier);

    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, get_cpu_rtv_handle(&context, rtv_heap, 1), clear_uint, 0, NULL);

    transition_resource_state(context.list, rt[1], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    check_sub_resource_uint(rt[1], 0, context.queue, context.list, 63u, 0u);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, rt[1], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    /* Test some less-than-valid aliasing use case where we clear RT1 but transition RT0 */
    ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, get_cpu_rtv_handle(&context, rtv_heap, 1), clear_red, 0, NULL);

    transition_resource_state(context.list, rt[0], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    /* On Adreno the image compression is incompatible between the two render target image formats */
    bug_if(is_adreno_device(context.device))
    check_sub_resource_uint(rt[0], 0, context.queue, context.list, 1u, 0u);
    reset_command_list(context.list, context.allocator);

    for (i = 0u; i < 2u; i++)
        ID3D12Resource_Release(rt[i]);

    ID3D12Heap_Release(heap);

    ID3D12Device_QueryInterface(context.device, &IID_ID3D12Device10, (void**)&device10);
    ID3D12GraphicsCommandList_QueryInterface(context.list, &IID_ID3D12GraphicsCommandList7, (void**)&list7);

    if (device10 && list7 && options12.EnhancedBarriersSupported)
    {
        /* Test per-resource enhanced barrier */
        memset(&resource_desc1, 0, sizeof(resource_desc1));
        resource_desc1.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        resource_desc1.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        resource_desc1.Width = 16u;
        resource_desc1.Height = 16u;
        resource_desc1.DepthOrArraySize = 1u;
        resource_desc1.MipLevels = 1u;
        resource_desc1.SampleDesc.Count = 1u;
        resource_desc1.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
        resource_desc1.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

        hr = ID3D12Device10_CreateCommittedResource3(device10, &heap_properties, D3D12_HEAP_FLAG_NONE,
                &resource_desc1, D3D12_BARRIER_LAYOUT_RENDER_TARGET, NULL, NULL, 0, NULL,
                &IID_ID3D12Resource, (void**)&rt[0]);
        ok(hr == S_OK, "Failed to create render target, hr %#x.\n", (int)hr);

        rtv_base = get_cpu_rtv_handle(&context, rtv_heap, 0);

        memset(&rtv_desc, 0, sizeof(rtv_desc));
        rtv_desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
        rtv_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;

        ID3D12Device_CreateRenderTargetView(context.device, rt[0], &rtv_desc, rtv_base);
        ID3D12GraphicsCommandList_ClearRenderTargetView(context.list, rtv_base, clear_blue, 0, NULL);

        memset(&barrier_group, 0, sizeof(barrier_group));
        barrier_group.Type = D3D12_BARRIER_TYPE_TEXTURE;
        barrier_group.NumBarriers = 1u;
        barrier_group.pTextureBarriers = &texture_barrier;

        memset(&texture_barrier, 0, sizeof(texture_barrier));
        texture_barrier.pResource = rt[0];
        texture_barrier.SyncBefore = D3D12_BARRIER_SYNC_RENDER_TARGET;
        texture_barrier.SyncAfter = D3D12_BARRIER_SYNC_COPY;
        texture_barrier.AccessBefore = D3D12_BARRIER_ACCESS_RENDER_TARGET;
        texture_barrier.AccessAfter = D3D12_BARRIER_ACCESS_COPY_SOURCE;
        texture_barrier.LayoutBefore = D3D12_BARRIER_LAYOUT_RENDER_TARGET;
        texture_barrier.LayoutAfter = D3D12_BARRIER_LAYOUT_COPY_SOURCE;
        texture_barrier.Subresources.NumArraySlices = 1u;
        texture_barrier.Subresources.NumMipLevels = 1u;
        texture_barrier.Subresources.NumPlanes = 1u;

        ID3D12GraphicsCommandList7_Barrier(list7, 1u, &barrier_group);

        check_sub_resource_uint(rt[0], 0, context.queue, context.list, 0xffff0000u, 0u);
        reset_command_list(context.list, context.allocator);

        ID3D12Resource_Release(rt[0]);

        /* Test depth-stencil with enhanced barriers */
        memset(&resource_desc1, 0, sizeof(resource_desc1));
        resource_desc1.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        resource_desc1.Format = DXGI_FORMAT_R32G8X24_TYPELESS;
        resource_desc1.Width = 16u;
        resource_desc1.Height = 16u;
        resource_desc1.DepthOrArraySize = 1u;
        resource_desc1.MipLevels = 1u;
        resource_desc1.SampleDesc.Count = 1u;
        resource_desc1.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
        resource_desc1.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

        hr = ID3D12Device10_CreateCommittedResource3(device10, &heap_properties, D3D12_HEAP_FLAG_NONE,
                &resource_desc1, D3D12_BARRIER_LAYOUT_DEPTH_STENCIL_WRITE, NULL, NULL, 0, NULL,
                &IID_ID3D12Resource, (void**)&ds);
        ok(hr == S_OK, "Failed to create depth-stencil resource, hr %#x.\n", (int)hr);

        memset(&dsv_desc, 0, sizeof(dsv_desc));
        dsv_desc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
        dsv_desc.Format = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;

        ID3D12Device_CreateDepthStencilView(context.device, ds, &dsv_desc, dsv);
        ID3D12GraphicsCommandList_ClearDepthStencilView(context.list, dsv,
                D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0u, 0u, NULL);

        memset(&texture_barrier, 0, sizeof(texture_barrier));
        texture_barrier.pResource = ds;
        texture_barrier.SyncBefore = D3D12_BARRIER_SYNC_DEPTH_STENCIL;
        texture_barrier.SyncAfter = D3D12_BARRIER_SYNC_COPY;
        texture_barrier.AccessBefore = D3D12_BARRIER_ACCESS_DEPTH_STENCIL_WRITE;
        texture_barrier.AccessAfter = D3D12_BARRIER_ACCESS_COPY_SOURCE;
        texture_barrier.LayoutBefore = D3D12_BARRIER_LAYOUT_DEPTH_STENCIL_WRITE;
        texture_barrier.LayoutAfter = D3D12_BARRIER_LAYOUT_COPY_SOURCE;
        texture_barrier.Subresources.NumArraySlices = 1u;
        texture_barrier.Subresources.NumMipLevels = 1u;
        texture_barrier.Subresources.NumPlanes = 1u;

        ID3D12GraphicsCommandList7_Barrier(list7, 1u, &barrier_group);

        check_sub_resource_float(ds, 0, context.queue, context.list, 1.0f, 0.0f);
        reset_command_list(context.list, context.allocator);

        ID3D12Resource_Release(ds);
    }

    ID3D12DescriptorHeap_Release(rtv_heap);
    ID3D12DescriptorHeap_Release(dsv_heap);

    if (device10)
        ID3D12Device10_Release(device10);

    if (list7)
        ID3D12GraphicsCommandList7_Release(list7);

    destroy_test_context(&context);
}

void test_deferred_clears_dsv_layout(void)
{
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pso_desc;
    D3D12_CPU_DESCRIPTOR_HANDLE ds_handle;
    struct test_context_desc desc;
    struct test_context context;
    ID3D12DescriptorHeap *dsv;
    ID3D12Resource *ds;
    unsigned int i, j;
    D3D12_VIEWPORT vp;
    D3D12_RECT sci;

    enum dsv_style
    {
        LAYER0 = 0,
        LAYER1,
        BOTH
    };

    /* Try to exhaustively test every possible combination that can come up. */
    static const struct test
    {
        enum dsv_style style;
        bool ro_depth;
        bool ro_stencil;
        D3D12_CLEAR_FLAGS clear;
        float depth;
        uint8_t stencil;
        float draw_depth;
        uint8_t draw_stencil;
        bool skip_draw;
    } tests[] = {
        { BOTH, false, false, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20 },
        { BOTH, true, false, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 11, 0.75f, 20 },
        { BOTH, false, true, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 12, 0.75f, 20 },
        { BOTH, true, true, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 13, 0.75f, 20 },

        /* Cannot promote fully due to partial subresource. */
        { LAYER0, false, false, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 30, 0.75f, 20 },
        { LAYER0, true, false, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 31, 0.75f, 20 },
        { LAYER0, false, true, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 32, 0.75f, 20 },
        { LAYER0, true, true, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 33, 0.75f, 20 },

        /* Cannot promote fully due to partial subresource. */
        { LAYER1, false, false, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20 },
        { LAYER1, true, false, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20 },
        { LAYER1, false, true, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20 },
        { LAYER1, true, true, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20 },

        /* Partial aspects clear, with and without all subresources active. */
        { BOTH, false, false, D3D12_CLEAR_FLAG_DEPTH, 0.5f, 10, 0.75f, 20 },
        { BOTH, false, false, D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20 },
        { BOTH, false, false, 0, 0.5f, 10, 0.75f, 20 },
        { BOTH, true, true, D3D12_CLEAR_FLAG_DEPTH, 0.5f, 10, 0.75f, 20 },
        { BOTH, true, true, D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20 },
        { BOTH, true, true, 0, 0.5f, 10, 0.75f, 20 },

        { LAYER0, false, false, D3D12_CLEAR_FLAG_DEPTH, 0.5f, 10, 0.75f, 20 },
        { LAYER1, false, false, D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20 },
        { LAYER1, false, false, 0, 0.5f, 10, 0.75f, 20 },
        { LAYER0, true, true, D3D12_CLEAR_FLAG_DEPTH, 0.5f, 10, 0.75f, 20 },
        { LAYER1, true, true, D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20 },
        { LAYER1, true, true, 0, 0.5f, 10, 0.75f, 20 },

        /* Skip draws, hit the pure clear path. */
        { BOTH, false, false, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20, true },
        { BOTH, false, false, D3D12_CLEAR_FLAG_DEPTH, 0.5f, 10, 0.75f, 20, true },
        { BOTH, false, false, D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20, true },

        { LAYER0, false, false, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20, true },
        { LAYER0, false, false, D3D12_CLEAR_FLAG_DEPTH, 0.5f, 10, 0.75f, 20, true },
        { LAYER0, false, false, D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20, true },

        { LAYER1, false, false, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20, true },
        { LAYER1, false, false, D3D12_CLEAR_FLAG_DEPTH, 0.5f, 10, 0.75f, 20, true },
        { LAYER1, false, false, D3D12_CLEAR_FLAG_STENCIL, 0.5f, 10, 0.75f, 20, true },
    };

#include "shaders/clear/headers/ps_deferred_clear.h"
#include "shaders/clear/headers/vs_deferred_clear.h"

    memset(&desc, 0, sizeof(desc));
    desc.no_render_target = true;
    desc.no_pipeline = true;
    desc.no_root_signature = true;

    if (!init_test_context(&context, &desc))
        return;

    dsv = create_cpu_descriptor_heap(context.device, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 12);

    /* With multiple subresources, it gets harder to deal with DSV promotion. */
    ds = create_default_texture2d(context.device, 16, 16, 2, 1,
            DXGI_FORMAT_D32_FLOAT_S8X24_UINT, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL,
            D3D12_RESOURCE_STATE_COPY_SOURCE);
    context.root_signature = create_32bit_constants_root_signature(context.device, 0, 1, D3D12_SHADER_VISIBILITY_VERTEX);

    init_pipeline_state_desc(&pso_desc, context.root_signature, DXGI_FORMAT_UNKNOWN,
            &vs_deferred_clear_dxbc, &ps_deferred_clear_dxbc, NULL);
    pso_desc.DSVFormat = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
    pso_desc.DepthStencilState.DepthEnable = TRUE;
    pso_desc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
    pso_desc.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    pso_desc.DepthStencilState.StencilEnable = TRUE;
    pso_desc.DepthStencilState.FrontFace.StencilPassOp = D3D12_STENCIL_OP_REPLACE;
    pso_desc.DepthStencilState.FrontFace.StencilFailOp = D3D12_STENCIL_OP_KEEP;
    pso_desc.DepthStencilState.FrontFace.StencilDepthFailOp = D3D12_STENCIL_OP_KEEP;
    pso_desc.DepthStencilState.FrontFace.StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    pso_desc.DepthStencilState.BackFace = pso_desc.DepthStencilState.FrontFace;
    pso_desc.DepthStencilState.StencilReadMask = 0xffu;
    pso_desc.DepthStencilState.StencilWriteMask = 0xffu;

    ID3D12Device_CreateGraphicsPipelineState(context.device, &pso_desc,
            &IID_ID3D12PipelineState, (void **)&context.pipeline_state);

    for (j = 0; j < 3; j++)
    {
        for (i = 0; i < 4; i++)
        {
            D3D12_DEPTH_STENCIL_VIEW_DESC dsv_desc;
            memset(&dsv_desc, 0, sizeof(dsv_desc));
            dsv_desc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
            dsv_desc.Format = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
            dsv_desc.Texture2DArray.FirstArraySlice = j & 1;
            dsv_desc.Texture2DArray.ArraySize = j == 2 ? 2 : 1;
            if (i & 1)
                dsv_desc.Flags |= D3D12_DSV_FLAG_READ_ONLY_DEPTH;
            if (i & 2)
                dsv_desc.Flags |= D3D12_DSV_FLAG_READ_ONLY_STENCIL;

            ID3D12Device_CreateDepthStencilView(context.device, ds,
                    &dsv_desc, get_cpu_dsv_handle(&context, dsv, 4 * j + i));
        }
    }

    for (i = 0; i < ARRAY_SIZE(tests); i++)
    {
        const struct test *test = &tests[i];

        vkd3d_test_set_context("Test %u", i);

        /* Covers both layers. */
        ds_handle = get_cpu_dsv_handle(&context, dsv, 8);

        /* Clear in a separate command list so we can focus on the tracking we care about. */
        transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_DEPTH_WRITE);
        ID3D12GraphicsCommandList_ClearDepthStencilView(context.list, ds_handle,
                D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0xff, 0, NULL);
        ID3D12GraphicsCommandList_Close(context.list);
        exec_command_list(context.queue, context.list);
        ID3D12GraphicsCommandList_Reset(context.list, context.allocator, NULL);
        /* Makes it easier to see where layout bugs happen. */
        wait_queue_idle(context.device, context.queue);

        begin_debug_region_printf(context.list, "Test %u", i);

        ds_handle = get_cpu_dsv_handle(&context, dsv, test->style * 4 + test->ro_stencil * 2 + test->ro_depth);
        ID3D12GraphicsCommandList_OMSetRenderTargets(context.list, 0, NULL, TRUE, &ds_handle);
        if (test->clear)
        {
            ID3D12GraphicsCommandList_ClearDepthStencilView(context.list, ds_handle, test->clear,
                    test->depth, test->stencil, 0, NULL);
        }
        ID3D12GraphicsCommandList_SetGraphicsRootSignature(context.list, context.root_signature);
        ID3D12GraphicsCommandList_SetPipelineState(context.list, context.pipeline_state);
        ID3D12GraphicsCommandList_IASetPrimitiveTopology(context.list, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstants(context.list, 0, 1, &test->draw_depth, 0);
        ID3D12GraphicsCommandList_OMSetStencilRef(context.list, test->draw_stencil);
        set_viewport(&vp, 0, 0, 16, 16, 0, 1);
        set_rect(&sci, 0, 0, 16, 16);
        ID3D12GraphicsCommandList_RSSetViewports(context.list, 1, &vp);
        ID3D12GraphicsCommandList_RSSetScissorRects(context.list, 1, &sci);

        if (!test->skip_draw)
            ID3D12GraphicsCommandList_DrawInstanced(context.list, 3, 1, 0, 0);

        transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_COPY_SOURCE);
        end_debug_region(context.list);

        for (j = 0; j < 2; j++)
        {
            float expected = 1.0f;
            if (test->style == BOTH || test->style == j)
            {
                if (test->clear & D3D12_CLEAR_FLAG_DEPTH)
                    expected = test->depth;

                /* We only draw to the base layer. */
                if (!test->ro_depth && !test->skip_draw && j == (test->style & 1))
                    expected = test->draw_depth;
            }
            check_sub_resource_float(ds, j + 0, context.queue, context.list, expected, 0);
            reset_command_list(context.list, context.allocator);
        }

        for (j = 0; j < 2; j++)
        {
            uint8_t expected = 0xff;
            if (test->style == BOTH || test->style == j)
            {
                if (test->clear & D3D12_CLEAR_FLAG_STENCIL)
                    expected = test->stencil;
                if (!test->ro_stencil && !test->skip_draw && j == (test->style & 1))
                    expected = test->draw_stencil;
            }
            check_sub_resource_uint8(ds, j + 2, context.queue, context.list, expected, 0);
            reset_command_list(context.list, context.allocator);
        }
    }
    vkd3d_test_set_context(NULL);

    ID3D12Resource_Release(ds);
    ID3D12DescriptorHeap_Release(dsv);
    destroy_test_context(&context);
}

void test_clear_bound_rtv_dsv(void)
{
    D3D12_CPU_DESCRIPTOR_HANDLE rtv_handle, dsv_handle;
    D3D12_FEATURE_DATA_ASYNC_COMMANDS async_commands;
    D3D12_RENDER_PASS_RENDER_TARGET_DESC pass_rtv[4];
    D3D12_RENDER_PASS_DEPTH_STENCIL_DESC pass_dsv;
    D3D12_FEATURE_DATA_D3D12_OPTIONS18 options18;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pso_desc;
    ID3D12DescriptorHeap *rtv_heap, *dsv_heap;
    ID3D12CommandAllocator *bundle_allocator;
    D3D12_RENDER_TARGET_VIEW_DESC rtv_desc;
    D3D12_DEPTH_STENCIL_VIEW_DESC dsv_desc;
    D3D12_HEAP_PROPERTIES heap_properties;
    const D3D12_BOX *clear_region_list[4];
    ID3D12GraphicsCommandList12 *list12;
    ID3D12GraphicsCommandList12 *bundle;
    D3D12_CLEAR_DATA rt_clear_values[4];
    D3D12_RESOURCE_DESC resource_desc;
    struct test_context_desc desc;
    struct resource_readback rb;
    struct test_context context;
    D3D12_BOX clear_regions[16];
    UINT clear_region_count[4];
    ID3D12Resource *rt, *ds;
    unsigned int i, j;
    HRESULT hr;

#include "shaders/clear/headers/ps_deferred_clear.h"
#include "shaders/clear/headers/vs_deferred_clear.h"

    static const FLOAT white[] = { 1.0f, 1.0f, 1.0f, 1.0f };

    union
    {
        float f;
        uint32_t ui;
    } depth;

    memset(&desc, 0, sizeof(desc));
    desc.no_render_target = true;
    desc.no_root_signature = true;
    desc.no_pipeline = true;
    if (!init_test_context(&context, &desc))
        return;

    memset(&async_commands, 0, sizeof(async_commands));
    hr = ID3D12Device_CheckFeatureSupport(context.device, D3D12_FEATURE_ASYNC_COMMANDS, &async_commands, sizeof(async_commands));

    if (FAILED(hr) || async_commands.Impl == D3D12_ASYNC_COMMANDS_IMPL_NOT_SUPPORTED)
    {
        skip("Async commands not supported.\n");
        destroy_test_context(&context);
        return;
    }

    ok(async_commands.Impl != D3D12_ASYNC_COMMANDS_IMPL_FALLBACK, "Got fallback implementation, which is supposed to be opt-in.\n");

    memset(&options18, 0, sizeof(options18));
    hr = ID3D12Device_CheckFeatureSupport(context.device, D3D12_FEATURE_D3D12_OPTIONS18, &options18, sizeof(options18));
    ok(hr == S_OK, "Failed to query D3D12_FEATURE_D3D12_OPTIONS18, hr %d.\n", (int)hr);

    hr = ID3D12GraphicsCommandList_QueryInterface(context.list, &IID_ID3D12GraphicsCommandList12, (void **)&list12);
    ok(hr == S_OK, "Failed to query ID3D12GraphicsCommandList12, hr %d.\n", (int)hr);

    context.viewport.TopLeftX = 0.0f;
    context.viewport.TopLeftY = 0.0f;
    context.viewport.Width = 4.0f;
    context.viewport.Height = 4.0f;
    context.viewport.MinDepth = 0.0f;
    context.viewport.MaxDepth = 1.0f;

    context.scissor_rect.left = 0u;
    context.scissor_rect.top = 0u;
    context.scissor_rect.right = 4u;
    context.scissor_rect.bottom = 4u;

    context.root_signature = create_32bit_constants_root_signature(context.device, 0, 1, D3D12_SHADER_VISIBILITY_VERTEX);

    init_pipeline_state_desc(&pso_desc, context.root_signature, DXGI_FORMAT_UNKNOWN,
            &vs_deferred_clear_dxbc, &ps_deferred_clear_dxbc, NULL);
    pso_desc.DSVFormat = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
    pso_desc.DepthStencilState.DepthEnable = TRUE;
    pso_desc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
    pso_desc.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    pso_desc.DepthStencilState.StencilEnable = TRUE;
    pso_desc.DepthStencilState.FrontFace.StencilPassOp = D3D12_STENCIL_OP_REPLACE;
    pso_desc.DepthStencilState.FrontFace.StencilFailOp = D3D12_STENCIL_OP_REPLACE;
    pso_desc.DepthStencilState.FrontFace.StencilDepthFailOp = D3D12_STENCIL_OP_REPLACE;
    pso_desc.DepthStencilState.FrontFace.StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    pso_desc.DepthStencilState.BackFace = pso_desc.DepthStencilState.FrontFace;
    pso_desc.DepthStencilState.StencilReadMask = 0xffu;
    pso_desc.DepthStencilState.StencilWriteMask = 0xffu;
    pso_desc.NumRenderTargets = 4u;

    for (i = 0u; i < 4u; i++)
    {
        pso_desc.RTVFormats[i] = DXGI_FORMAT_R8G8B8A8_UNORM;
        pso_desc.BlendState.RenderTarget[i].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    }

    hr = ID3D12Device_CreateGraphicsPipelineState(context.device, &pso_desc,
            &IID_ID3D12PipelineState, (void **)&context.pipeline_state);
    ok(hr == S_OK, "Failed to create pipeline, hr %#x.\n", (int)hr);

    rtv_heap = create_cpu_descriptor_heap(context.device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 5);
    dsv_heap = create_cpu_descriptor_heap(context.device, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 2);

    memset(&heap_properties, 0, sizeof(heap_properties));
    heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;

    memset(&resource_desc, 0, sizeof(resource_desc));
    resource_desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    resource_desc.Width = 4;
    resource_desc.Height = 4;
    resource_desc.DepthOrArraySize = 4;
    resource_desc.MipLevels = 1;
    resource_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    resource_desc.SampleDesc.Count = 1;
    resource_desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    resource_desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

    hr = ID3D12Device_CreateCommittedResource(context.device, &heap_properties, D3D12_HEAP_FLAG_NONE,
            &resource_desc, D3D12_RESOURCE_STATE_RENDER_TARGET, NULL, &IID_ID3D12Resource, (void**)&rt);
    ok(hr == S_OK, "Failed to create render target, hr %#x.\n", (int)hr);

    resource_desc.Format = DXGI_FORMAT_R32G8X24_TYPELESS;
    resource_desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

    hr = ID3D12Device_CreateCommittedResource(context.device, &heap_properties, D3D12_HEAP_FLAG_NONE,
            &resource_desc, D3D12_RESOURCE_STATE_DEPTH_WRITE, NULL, &IID_ID3D12Resource, (void**)&ds);
    ok(hr == S_OK, "Failed to create depth-stencil image, hr %#x.\n", (int)hr);

    memset(&rtv_desc, 0, sizeof(rtv_desc));
    rtv_desc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
    rtv_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    rtv_desc.Texture2DArray.FirstArraySlice = 0;
    rtv_desc.Texture2DArray.ArraySize = 4;

    ID3D12Device_CreateRenderTargetView(context.device, rt, &rtv_desc, get_cpu_rtv_handle(&context, rtv_heap, 0));

    for (i = 0; i < 4; i++)
    {
        rtv_desc.Texture2DArray.FirstArraySlice = i;
        rtv_desc.Texture2DArray.ArraySize = 1;

        ID3D12Device_CreateRenderTargetView(context.device, rt, &rtv_desc, get_cpu_rtv_handle(&context, rtv_heap, i + 1));
    }

    memset(&dsv_desc, 0, sizeof(dsv_desc));
    dsv_desc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
    dsv_desc.Format = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
    dsv_desc.Texture2DArray.FirstArraySlice = 0;
    dsv_desc.Texture2DArray.ArraySize = 4;

    ID3D12Device_CreateDepthStencilView(context.device, ds, &dsv_desc, get_cpu_dsv_handle(&context, dsv_heap, 0));

    dsv_desc.Texture2DArray.ArraySize = 1;
    ID3D12Device_CreateDepthStencilView(context.device, ds, &dsv_desc, get_cpu_dsv_handle(&context, dsv_heap, 1));

    /* Bind four render targets + DSV, draw, then clear DSV + RT 0, 1, 3 (not 2). */
    ID3D12GraphicsCommandList12_DiscardResource(list12, rt, NULL);
    ID3D12GraphicsCommandList12_DiscardResource(list12, ds, NULL);

    depth.f = 1.0f;

    memset(rt_clear_values, 0, sizeof(rt_clear_values));
    rt_clear_values[0].Floats[0] = 1.0f;
    rt_clear_values[1].Floats[1] = 1.0f;
    rt_clear_values[2].Floats[2] = 1.0f;
    rt_clear_values[3].Floats[3] = 1.0f;

    rtv_handle = get_cpu_rtv_handle(&context, rtv_heap, 1);
    dsv_handle = get_cpu_dsv_handle(&context, dsv_heap, 1);

    ID3D12GraphicsCommandList12_SetGraphicsRootSignature(list12, context.root_signature);
    ID3D12GraphicsCommandList12_SetGraphicsRoot32BitConstant(list12, 0, depth.ui, 0);
    ID3D12GraphicsCommandList12_SetPipelineState(list12, context.pipeline_state);
    ID3D12GraphicsCommandList12_RSSetViewports(list12, 1, &context.viewport);
    ID3D12GraphicsCommandList12_RSSetScissorRects(list12, 1, &context.scissor_rect);
    ID3D12GraphicsCommandList12_IASetPrimitiveTopology(list12, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList12_OMSetStencilRef(list12, 0xae);
    ID3D12GraphicsCommandList12_OMSetRenderTargets(list12, 4, &rtv_handle, TRUE, &dsv_handle);
    ID3D12GraphicsCommandList12_DrawInstanced(list12, 3, 1, 0, 0);

    ID3D12GraphicsCommandList12_ClearBoundDepthStencilView(list12,
            D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0xff, 0, NULL);
    ID3D12GraphicsCommandList12_ClearBoundRenderTargetViews(list12, 0b1011, rt_clear_values, 0, NULL);

    transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition_resource_state(context.list, rt, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    check_sub_resource_uint(rt, 0, context.queue, context.list, 0x000000ffu, 0);
    reset_command_list(context.list, context.allocator);
    check_sub_resource_uint(rt, 1, context.queue, context.list, 0x0000ff00u, 0);
    reset_command_list(context.list, context.allocator);
    check_sub_resource_uint(rt, 2, context.queue, context.list, 0xffff00ffu, 0);
    reset_command_list(context.list, context.allocator);
    check_sub_resource_uint(rt, 3, context.queue, context.list, 0xff000000u, 0);
    reset_command_list(context.list, context.allocator);

    check_sub_resource_float(ds, 0, context.queue, context.list, 1.0f, 0.0f);
    reset_command_list(context.list, context.allocator);
    check_sub_resource_uint8(ds, 4, context.queue, context.list, 0xffu, 0);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_DEPTH_WRITE);
    transition_resource_state(context.list, rt, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    /* Re-bind the same render targets and test clear regions */
    for (i = 0; i < 16; i++)
    {
        D3D12_BOX *box = &clear_regions[i];
        box->left = i % 4;
        box->top = i / 4;
        box->front = 0;
        box->right = box->left + 1;
        box->bottom = box->top + 1;
        box->back = 1;
    }

    for (i = 0; i < 4; i++)
    {
        clear_region_count[i] = i + 1;
        clear_region_list[i] = &clear_regions[4 * i];

        rt_clear_values[i].Floats[0] = 1.0f;
        rt_clear_values[i].Floats[1] = 1.0f;
        rt_clear_values[i].Floats[2] = 1.0f;
        rt_clear_values[i].Floats[3] = 1.0f;
    }

    ID3D12GraphicsCommandList12_OMSetRenderTargets(list12, 4, &rtv_handle, TRUE, &dsv_handle);
    ID3D12GraphicsCommandList12_ClearBoundRenderTargetViews(list12, 0b1111,
            rt_clear_values, clear_region_count, clear_region_list);

    for (i = 0; i < 16; i++)
        ID3D12GraphicsCommandList12_ClearBoundDepthStencilView(list12, D3D12_CLEAR_FLAG_STENCIL, 1.0f, i * 0x11, 1, &clear_regions[i]);

    transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition_resource_state(context.list, rt, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    for (i = 0; i < 4; i++)
    {
        vkd3d_test_set_context("Test %u", i);
        get_texture_readback_with_command_list(rt, i, &rb, context.queue, context.list);

        for (j = 0; j < 16; j++)
        {
            unsigned int col = j % 4;
            unsigned int row = j / 4;

            unsigned int got = get_readback_uint(&rb, col, row, 0);
            unsigned int expected = 0xffffffffu;

            if (row != i || col > i)
                expected = i == 2 ? 0xffff00ffu : (0xffu << (8u * i));

            ok(got == expected, "Got %#x, expected %#x at %u,%u.\n", got, expected, col, row);
        }

        release_resource_readback(&rb);
        reset_command_list(context.list, context.allocator);
    }
    vkd3d_test_set_context(NULL);

    get_texture_readback_with_command_list(ds, 4, &rb, context.queue, context.list);

    for (i = 0; i < 16; i++)
    {
        unsigned int got = get_readback_uint8(&rb, i % 4, i / 4);
        unsigned int expected = i * 0x11;

        ok(got == expected, "Got %#x, expected %#x at %u,%u.\n", got, expected, i % 4, i / 4);
    }

    release_resource_readback(&rb);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_DEPTH_WRITE);
    transition_resource_state(context.list, rt, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    /* Test correct ordering between ClearRTV and ClearBoundRTV */
    memset(rt_clear_values, 0, sizeof(rt_clear_values));
    rt_clear_values[0].Floats[0] = 1.0f;
    rt_clear_values[1].Floats[1] = 1.0f;
    rt_clear_values[2].Floats[2] = 1.0f;
    rt_clear_values[3].Floats[3] = 1.0f;

    /* Ensure clearing unbound RTs is a no-op and doesn't crash */
    ID3D12GraphicsCommandList12_ClearRenderTargetView(list12, get_cpu_rtv_handle(&context, rtv_heap, 0), white, 0, NULL);
    ID3D12GraphicsCommandList12_ClearBoundRenderTargetViews(list12, 0b0001, rt_clear_values, 0, NULL);

    ID3D12GraphicsCommandList12_OMSetRenderTargets(list12, 4, &rtv_handle, TRUE, &dsv_handle);
    ID3D12GraphicsCommandList12_ClearDepthStencilView(list12, dsv_handle,
            D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.0f, 0u, 0, NULL);

    ID3D12GraphicsCommandList12_ClearBoundRenderTargetViews(list12, 0b0010, rt_clear_values, 0, NULL);
    ID3D12GraphicsCommandList12_ClearRenderTargetView(list12, get_cpu_rtv_handle(&context, rtv_heap, 1), white, 0, NULL);

    ID3D12GraphicsCommandList12_ClearRenderTargetView(list12, get_cpu_rtv_handle(&context, rtv_heap, 2), white, 0, NULL);
    ID3D12GraphicsCommandList12_ClearBoundRenderTargetViews(list12, 0b0100, rt_clear_values, 0, NULL);

    transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition_resource_state(context.list, rt, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    check_sub_resource_uint(rt, 0, context.queue, context.list, 0xffffffffu, 0);
    reset_command_list(context.list, context.allocator);
    check_sub_resource_uint(rt, 1, context.queue, context.list, 0xffffffffu, 0);
    reset_command_list(context.list, context.allocator);
    check_sub_resource_uint(rt, 2, context.queue, context.list, 0x00ff0000u, 0);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_DEPTH_WRITE);
    transition_resource_state(context.list, rt, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    /* Test bundle */
    hr = ID3D12Device_CreateCommandAllocator(context.device, D3D12_COMMAND_LIST_TYPE_BUNDLE, &IID_ID3D12CommandAllocator, (void **)&bundle_allocator);
    ok(hr == S_OK, "Failed to create bundle allocator, hr %#x.\n", (int)hr);

    hr = ID3D12Device_CreateCommandList(context.device, 0, D3D12_COMMAND_LIST_TYPE_BUNDLE, bundle_allocator,
            context.pipeline_state, &IID_ID3D12GraphicsCommandList12, (void **)&bundle);
    ok(hr == S_OK, "Failed to create bundle, hr %#x.\n", (int)hr);

    ID3D12GraphicsCommandList12_ClearBoundRenderTargetViews(bundle, 0b1011, rt_clear_values, 0, NULL);
    ID3D12GraphicsCommandList12_ClearBoundDepthStencilView(bundle, D3D12_CLEAR_FLAG_DEPTH, 0.5f, 0xff, 0, NULL);
    ID3D12GraphicsCommandList12_ClearBoundDepthStencilView(bundle, D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0xae, 0, NULL);

    hr = ID3D12GraphicsCommandList12_Close(bundle);
    ok(hr == S_OK, "Failed to close bundle, hr %#x.\n", (int)hr);

    for (i = 0; i < 4; i++)
        ID3D12GraphicsCommandList12_ClearRenderTargetView(list12, get_cpu_rtv_handle(&context, rtv_heap, i), white, 0, NULL);

    ID3D12GraphicsCommandList12_OMSetRenderTargets(list12, 4, &rtv_handle, TRUE, &dsv_handle);
    ID3D12GraphicsCommandList12_ExecuteBundle(list12, (ID3D12GraphicsCommandList *)bundle);

    transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition_resource_state(context.list, rt, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    check_sub_resource_uint(rt, 0, context.queue, context.list, 0x000000ffu, 0);
    reset_command_list(context.list, context.allocator);
    check_sub_resource_uint(rt, 1, context.queue, context.list, 0x0000ff00u, 0);
    reset_command_list(context.list, context.allocator);
    check_sub_resource_uint(rt, 2, context.queue, context.list, 0xffffffffu, 0);
    reset_command_list(context.list, context.allocator);
    check_sub_resource_uint(rt, 3, context.queue, context.list, 0xff000000u, 0);
    reset_command_list(context.list, context.allocator);

    check_sub_resource_float(ds, 0, context.queue, context.list, 0.5f, 0.0f);
    reset_command_list(context.list, context.allocator);
    check_sub_resource_uint8(ds, 4, context.queue, context.list, 0xae, 0);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_DEPTH_WRITE);
    transition_resource_state(context.list, rt, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    ID3D12GraphicsCommandList12_Release(bundle);
    ID3D12CommandAllocator_Release(bundle_allocator);

    /* Test nontrivial render pass scenario. Render target bits refer to the actual
     * bound RT index, so anything with PRESERVE_LOCAL_SRV/UAV access must be ignored. */
    if (options18.RenderPassesValid)
    {
        memset(pass_rtv, 0, sizeof(pass_rtv));

        for (i = 0; i < 4; i++)
        {
            pass_rtv[i].cpuDescriptor = get_cpu_rtv_handle(&context, rtv_heap, i + 1u);
            pass_rtv[i].BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;
            pass_rtv[i].EndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE_LOCAL_RENDER;
        }

        pass_rtv[0].EndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE_LOCAL_SRV;
        pass_rtv[3].EndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE_LOCAL_SRV;

        memset(&pass_dsv, 0, sizeof(pass_dsv));
        pass_dsv.cpuDescriptor = get_cpu_dsv_handle(&context, dsv_heap, 1u);
        pass_dsv.DepthBeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;
        pass_dsv.DepthEndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE_LOCAL_RENDER;
        pass_dsv.StencilBeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;
        pass_dsv.StencilEndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE_LOCAL_RENDER;

        /* Start pass and clear RT 0 and 3, as well as DS */
        ID3D12GraphicsCommandList12_BeginRenderPass(list12, 4, pass_rtv, &pass_dsv, D3D12_RENDER_PASS_FLAG_NONE);

        ID3D12GraphicsCommandList12_ClearBoundRenderTargetViews(list12, 0b1001, rt_clear_values, 0, NULL);
        ID3D12GraphicsCommandList12_ClearBoundDepthStencilView(list12,
                D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.75f, 0xfe, 0, NULL);

        ID3D12GraphicsCommandList12_EndRenderPass(list12);

        for (i = 0; i < 4; i++)
        {
            pass_rtv[i].BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE_LOCAL_RENDER;
            pass_rtv[i].EndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
        }

        pass_rtv[0].BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE_LOCAL_SRV;
        pass_rtv[3].BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE_LOCAL_SRV;

        pass_dsv.DepthBeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE_LOCAL_RENDER;
        pass_dsv.DepthEndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
        pass_dsv.StencilBeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE_LOCAL_RENDER;
        pass_dsv.StencilEndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;

        transition_sub_resource_state(context.list, rt, 0, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        transition_sub_resource_state(context.list, rt, 3, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

        ID3D12GraphicsCommandList12_BeginRenderPass(list12, 4, pass_rtv, &pass_dsv, D3D12_RENDER_PASS_FLAG_NONE);

        ID3D12GraphicsCommandList12_ClearBoundRenderTargetViews(list12, 0b0011, &rt_clear_values[1], 0, NULL);
        ID3D12GraphicsCommandList12_ClearBoundDepthStencilView(list12,
                D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.75f, 0xfe, 0, NULL);

        ID3D12GraphicsCommandList12_EndRenderPass(list12);

        transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_COPY_SOURCE);

        transition_sub_resource_state(context.list, rt, 0, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE);
        transition_sub_resource_state(context.list, rt, 1, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
        transition_sub_resource_state(context.list, rt, 2, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
        transition_sub_resource_state(context.list, rt, 3, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE);

        check_sub_resource_uint(rt, 0, context.queue, context.list, 0x000000ffu, 0);
        reset_command_list(context.list, context.allocator);
        check_sub_resource_uint(rt, 1, context.queue, context.list, 0x0000ff00u, 0);
        reset_command_list(context.list, context.allocator);
        check_sub_resource_uint(rt, 2, context.queue, context.list, 0x00ff0000u, 0);
        reset_command_list(context.list, context.allocator);
        check_sub_resource_uint(rt, 3, context.queue, context.list, 0xff000000u, 0);
        reset_command_list(context.list, context.allocator);

        check_sub_resource_float(ds, 0, context.queue, context.list, 0.75f, 0.0f);
        reset_command_list(context.list, context.allocator);
        check_sub_resource_uint8(ds, 4, context.queue, context.list, 0xfe, 0);
        reset_command_list(context.list, context.allocator);

        transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_DEPTH_WRITE);
        transition_resource_state(context.list, rt, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    }

    /* Test clearing individual layers of layered RT */
    rtv_handle = get_cpu_rtv_handle(&context, rtv_heap, 0);
    dsv_handle = get_cpu_dsv_handle(&context, dsv_heap, 0);

    ID3D12GraphicsCommandList12_OMSetRenderTargets(list12, 1, &rtv_handle, FALSE, &dsv_handle);

    for (i = 0; i < 4; i++)
    {
        rt_clear_values[0].Floats[0] = 0.0f;
        rt_clear_values[0].Floats[1] = 0.0f;
        rt_clear_values[0].Floats[2] = 0.0f;
        rt_clear_values[0].Floats[3] = (float)i / 255.0f;

        clear_region_count[0] = 1;
        clear_region_list[0] = clear_regions;

        clear_regions[0].left = 0;
        clear_regions[0].top = 0;
        clear_regions[0].front = i;
        clear_regions[0].right = 4;
        clear_regions[0].bottom = 4;
        clear_regions[0].back = i + 1;

        ID3D12GraphicsCommandList12_ClearBoundRenderTargetViews(list12, 0x1u, rt_clear_values, clear_region_count, clear_region_list);
        ID3D12GraphicsCommandList12_ClearBoundDepthStencilView(list12,
                D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.25f, 0x1u << i, 1u, clear_regions);
    }

    transition_resource_state(context.list, ds, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition_resource_state(context.list, rt, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);

    for (i = 0; i < 4; i++)
    {
        check_sub_resource_uint(rt, i, context.queue, context.list, i << 24, 0);
        reset_command_list(context.list, context.allocator);

        check_sub_resource_float(ds, i, context.queue, context.list, 0.25f, 0.0f);
        reset_command_list(context.list, context.allocator);

        check_sub_resource_uint8(ds, i + 4u, context.queue, context.list, 1u << i, 0);
        reset_command_list(context.list, context.allocator);
    }

    ID3D12Resource_Release(rt);
    ID3D12Resource_Release(ds);

    ID3D12DescriptorHeap_Release(rtv_heap);
    ID3D12DescriptorHeap_Release(dsv_heap);

    ID3D12GraphicsCommandList12_Release(list12);
    destroy_test_context(&context);
}

void test_fill_buffers(void)
{
    D3D12_FEATURE_DATA_ASYNC_COMMANDS async_commands;
    D3D12_HEAP_PROPERTIES heap_properties;
    ID3D12DescriptorHeap *descriptor_heap;
    ID3D12GraphicsCommandList12 *list12;
    D3D12_FILL_BUFFER_DESC *fill_desc;
    D3D12_RESOURCE_DESC resource_desc;
    struct test_context context;
    struct resource_readback rb;
    ID3D12Resource *resource;
    UINT64 dst_offset;
    unsigned int i, j;
    HRESULT hr;

    static const struct
    {
        DXGI_FORMAT format;
        uint32_t byte_size;
        uint32_t rep_count;
        D3D12_CLEAR_DATA clear_data;
        uint8_t expected_bytes[16];
    }
    tests[] =
    {
        /* Unaligned fills */
        { DXGI_FORMAT_UNKNOWN, 1, 1, { .Bytes = { 0xae } } },
        { DXGI_FORMAT_R8_UINT, 1, 3, { .Uints = { 0xdeadbeef } }, { 0xef } },

        /* Large fill pattern */
        { DXGI_FORMAT_UNKNOWN, 16, 7, { .Bytes = {
                0x01, 0x02, 0x03, 0x04,
                0x11, 0x12, 0x13, 0x14,
                0x21, 0x22, 0x23, 0x24,
                0x31, 0x32, 0x33, 0x34,
        } } },

        /* Large pattern with one use only */
        { DXGI_FORMAT_UNKNOWN, 16, 1, { .Bytes = {
                0x05, 0x06, 0x07, 0x08,
                0x15, 0x16, 0x17, 0x18,
                0x25, 0x26, 0x27, 0x28,
                0x35, 0x36, 0x37, 0x38,
        } } },

        /* Large pattern that can be promoted to dwords */
        { DXGI_FORMAT_UNKNOWN, 12, 6, { .Bytes = {
                0x41, 0x42, 0x43, 0x44,
                0x41, 0x42, 0x43, 0x44,
                0x41, 0x42, 0x43, 0x44,
        } } },

        /* Large pattern that can be promoted to dwords */
        { DXGI_FORMAT_UNKNOWN, 8, 2, { .Bytes = {
                0x51, 0x52, 0x51, 0x52,
                0x51, 0x52, 0x51, 0x52,
        } } },

        /* Large pattern that cannot be promoted */
        { DXGI_FORMAT_UNKNOWN, 8, 3, { .Bytes = {
                0x61, 0x62, 0x61, 0x62,
                0x61, 0x62, 0x61, 0x62,
        } } },

        /* Two-byte patterns */
        { DXGI_FORMAT_UNKNOWN, 2, 3, { .Bytes = { 0x71, 0x72 } } },
        { DXGI_FORMAT_UNKNOWN, 2, 2, { .Bytes = { 0x73, 0x74 } } },

        /* Test various formatted clears */
        { DXGI_FORMAT_R32G32B32A32_FLOAT, 16, 3, { .Floats = { 0.5f, 1.0f, 2.0f, 3.0f } }, {
                0x00, 0x00, 0x00, 0x3f,
                0x00, 0x00, 0x80, 0x3f,
                0x00, 0x00, 0x00, 0x40,
                0x00, 0x00, 0x40, 0x40,
        } },

        { DXGI_FORMAT_R32G32B32A32_FLOAT, 16, 2, { .Floats = { 6.5f, 6.5f, 6.5f, 6.5f } }, {
                0x00, 0x00, 0xd0, 0x40,
                0x00, 0x00, 0xd0, 0x40,
                0x00, 0x00, 0xd0, 0x40,
                0x00, 0x00, 0xd0, 0x40,
        } },

        { DXGI_FORMAT_R10G10B10A2_UINT, 4, 8, { .Uints = { 0x123, 0x456, 0x789, 0x3 } }, { 0x23, 0x59, 0x91, 0xf8 } },

        { DXGI_FORMAT_R8_UNORM, 1, 4, { .Floats = { 0.33f } }, { 0x54 } },
        { DXGI_FORMAT_R8G8_UNORM, 2, 2, { .Floats = { 0.66f, 1.0f } }, { 0xa8, 0xff } },

        { DXGI_FORMAT_R8_SINT, 1, 8, { .Sints = { -3 } }, { 0xfd } },
        { DXGI_FORMAT_R8G8_SINT, 2, 6, { .Sints = { -4, 5 } }, { 0xfc, 0x05 } },

        { DXGI_FORMAT_R8G8B8A8_UINT, 4, 1, { .Uints = { 0x80, 0x81, 0x82, 0x83 } }, { 0x80, 0x81, 0x82, 0x83 } },
        { DXGI_FORMAT_R8G8B8A8_UINT, 4, 20, { .Uints = { 0x90, 0x91, 0x92, 0x93 } }, { 0x90, 0x91, 0x92, 0x93 } },

        { DXGI_FORMAT_R16G16_UINT, 4, 1, { .Uints = { 0xa1a0, 0xa3a2 } }, { 0xa0, 0xa1, 0xa2, 0xa3 } },
        { DXGI_FORMAT_R16G16_UINT, 4, 21, { .Uints = { 0xb1b0, 0xb3b2 } }, { 0xb0, 0xb1, 0xb2, 0xb3 } },

        { DXGI_FORMAT_R16G16B16A16_UINT, 8, 3, { .Uints = { 0xc1c0, 0xc3c2, 0xffffc5c4, 0xc7c6 } }, {
                0xc0, 0xc1, 0xc2, 0xc3,
                0xc4, 0xc5, 0xc6, 0xc7,
        } },

        { DXGI_FORMAT_R32_UINT, 4, 6, { .Uints = { 0xdeadbeef } }, { 0xef, 0xbe, 0xad, 0xde } },
        { DXGI_FORMAT_R32G32_UINT, 8, 7, { .Uints = { 0xf00, 0xba2} }, {
                0x00, 0x0f, 0x00, 0x00,
                0xa2, 0x0b, 0x00, 0x00,
        } },
    };

    D3D12_FILL_BUFFER_DESC batched_desc[ARRAY_SIZE(tests)];

    if (!init_compute_test_context(&context))
        return;

    memset(&async_commands, 0, sizeof(async_commands));
    hr = ID3D12Device_CheckFeatureSupport(context.device, D3D12_FEATURE_ASYNC_COMMANDS, &async_commands, sizeof(async_commands));

    if (FAILED(hr) || async_commands.Impl == D3D12_ASYNC_COMMANDS_IMPL_NOT_SUPPORTED)
    {
        skip("Async commands not supported.\n");
        destroy_test_context(&context);
        return;
    }

    ok(async_commands.Impl != D3D12_ASYNC_COMMANDS_IMPL_FALLBACK, "Got fallback implementation, which is supposed to be opt-in.\n");

    hr = ID3D12GraphicsCommandList_QueryInterface(context.list, &IID_ID3D12GraphicsCommandList12, (void **)&list12);
    ok(hr == S_OK, "Failed to query ID3D12GraphicsCommandList12, hr %d.\n", (int)hr);

    descriptor_heap = create_gpu_descriptor_heap(context.device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 4096);

    memset(&heap_properties, 0, sizeof(heap_properties));
    heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;

    memset(&resource_desc, 0, sizeof(resource_desc));
    resource_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    resource_desc.Width = 65535u;
    resource_desc.Height = 1;
    resource_desc.DepthOrArraySize = 1;
    resource_desc.SampleDesc.Count = 1;
    resource_desc.MipLevels = 1;
    resource_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    hr = ID3D12Device_CreateCommittedResource(context.device, &heap_properties, D3D12_HEAP_FLAG_NONE,
            &resource_desc, D3D12_RESOURCE_STATE_COPY_DEST, NULL, &IID_ID3D12Resource, (void**)&resource);
    ok(hr == S_OK, "Failed to create buffer, hr %#x.\n", (int)hr);

    memset(batched_desc, 0, sizeof(batched_desc));

    dst_offset = 0;

    for (i = 0; i < ARRAY_SIZE(tests); i++)
    {
        dst_offset += tests[i].byte_size;
        dst_offset &= -tests[i].byte_size;

        fill_desc = &batched_desc[i];
        fill_desc->pBuffer = resource;
        fill_desc->Offset = dst_offset;
        fill_desc->Format = tests[i].format;
        fill_desc->FillValue = tests[i].clear_data;
        fill_desc->RepeatCount = tests[i].rep_count;

        if (!fill_desc->Format)
            fill_desc->RawPatternSizeInBytes = tests[i].byte_size;

        dst_offset += tests[i].byte_size * tests[i].rep_count;
    }

    assert(dst_offset <= resource_desc.Width);

    ID3D12GraphicsCommandList12_SetDescriptorHeaps(list12, 1, &descriptor_heap);
    ID3D12GraphicsCommandList12_FillBuffers(list12, ARRAY_SIZE(batched_desc), batched_desc);
    transition_resource_state(context.list, resource, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);

    get_buffer_readback_with_command_list(resource, DXGI_FORMAT_R8_UINT, &rb, context.queue, context.list);

    dst_offset = 0;

    for (i = 0; i < ARRAY_SIZE(tests); i++)
    {
        vkd3d_test_set_context("Test %u", i);

        dst_offset += tests[i].byte_size;
        dst_offset &= -tests[i].byte_size;

        for (j = 0; j < tests[i].byte_size * tests[i].rep_count; j++)
        {
            const uint8_t *expected_bytes = tests[i].format
                    ? tests[i].expected_bytes
                    : tests[i].clear_data.Bytes;

            uint32_t got = get_readback_uint8(&rb, dst_offset + j, 0);
            uint32_t expected = expected_bytes[j % tests[i].byte_size];

            ok(got == expected, "Got %#x, expected %#x at %u.\n", got, expected, j);
        }

        dst_offset += tests[i].byte_size * tests[i].rep_count;
    }
    vkd3d_test_set_context(NULL);

    release_resource_readback(&rb);
    reset_command_list(context.list, context.allocator);

    ID3D12Resource_Release(resource);

    /* Stress-test very large buffers that exceed typical view sizes */
    resource_desc.Width = 3ull << 29; /* 1.5GiB */

    hr = ID3D12Device_CreateCommittedResource(context.device, &heap_properties, D3D12_HEAP_FLAG_NONE,
            &resource_desc, D3D12_RESOURCE_STATE_COPY_DEST, NULL, &IID_ID3D12Resource, (void**)&resource);
    ok(hr == S_OK, "Failed to create buffer, hr %#x.\n", (int)hr);

    /* Test filling the entire buffer with a trivial dword pattern */
    fill_desc = &batched_desc[0];

    memset(fill_desc, 0, sizeof(*fill_desc));
    fill_desc->pBuffer = resource;
    fill_desc->Offset = 0;
    fill_desc->FillValue.Uints[0] = 0xdeadbeef;
    fill_desc->RawPatternSizeInBytes = sizeof(uint32_t);
    fill_desc->RepeatCount = resource_desc.Width / fill_desc->RawPatternSizeInBytes;

    ID3D12GraphicsCommandList12_SetDescriptorHeaps(list12, 1, &descriptor_heap);
    ID3D12GraphicsCommandList12_FillBuffers(list12, 1, fill_desc);
    transition_resource_state(context.list, resource, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);

    get_buffer_readback_with_command_list(resource, DXGI_FORMAT_R32_TYPELESS, &rb, context.queue, context.list);

    for (i = 0; i < 256; i++)
    {
        uint32_t got_start = get_readback_uint(&rb, i, 0, 0);
        uint32_t got_end = get_readback_uint(&rb, fill_desc->RepeatCount - i - 1, 0, 0);
        uint32_t expected = fill_desc->FillValue.Uints[0];

        ok(got_start == expected, "Got %#x, expected %#x at %u.\n", got_start, expected, i);
        ok(got_end == expected, "Got %#x, expected %#x at %u.\n", got_end, expected, i);
    }

    release_resource_readback(&rb);
    reset_command_list(context.list, context.allocator);

    transition_resource_state(context.list, resource, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_COPY_DEST);

    /* Test overwriting all but the first and last elements with a typed pattern */
    memset(fill_desc, 0, sizeof(*fill_desc));
    fill_desc->pBuffer = resource;
    fill_desc->Offset = sizeof(uint32_t);
    fill_desc->Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    fill_desc->FillValue.Floats[0] = 1.0f;
    fill_desc->FillValue.Floats[1] = 0.66f;
    fill_desc->FillValue.Floats[2] = 0.33f;
    fill_desc->FillValue.Floats[3] = 0.0f;
    fill_desc->RepeatCount = resource_desc.Width / sizeof(uint32_t) - 2u;

    ID3D12GraphicsCommandList12_SetDescriptorHeaps(list12, 1, &descriptor_heap);
    ID3D12GraphicsCommandList12_FillBuffers(list12, 1, fill_desc);
    transition_resource_state(context.list, resource, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);

    get_buffer_readback_with_command_list(resource, DXGI_FORMAT_R32_TYPELESS, &rb, context.queue, context.list);

    for (i = 0; i < 256; i++)
    {
        uint32_t got_start = get_readback_uint(&rb, i, 0, 0);
        uint32_t got_end = get_readback_uint(&rb, resource_desc.Width / sizeof(uint32_t) - i - 1, 0, 0);
        uint32_t expected = i ? 0x0054a8ffu : 0xdeadbeefu;

        ok(got_start == expected, "Got %#x, expected %#x at %u.\n", got_start, expected, i);
        ok(got_end == expected, "Got %#x, expected %#x at %u.\n", got_end, expected, i);
    }

    release_resource_readback(&rb);

    ID3D12DescriptorHeap_Release(descriptor_heap);
    ID3D12Resource_Release(resource);
    ID3D12GraphicsCommandList12_Release(list12);
    destroy_test_context(&context);
}

static void test_clear_texture_subresources(D3D12_COMMAND_LIST_TYPE queue_type)
{
#define RT_FLAG D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET
#define DS_FLAG D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL
#define UAV_FLAG D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS

    unsigned int subsample_x, subsample_y, format_size;
    D3D12_FEATURE_DATA_ASYNC_COMMANDS async_commands;
    ID3D12Resource *resource, *resolve_resource;
    struct test_context_desc context_desc;
    D3D12_TEXTURE_BARRIER texture_barrier;
    D3D12_HEAP_PROPERTIES heap_properties;
    ID3D12DescriptorHeap *descriptor_heap;
    ID3D12GraphicsCommandList12 *list12;
    D3D12_CLEAR_TEXTURE_DESC clear_desc;
    D3D12_RESOURCE_DESC1 resource_desc;
    unsigned int i, p, m, l, x, y, z;
    struct resource_readback rb;
    struct test_context context;
    D3D12_BARRIER_GROUP barrier;
    unsigned int layers, depth;
    bool use_box, cast_format;
    ID3D12Device16 *device16;
    HRESULT hr;

    static const struct test_t
    {
        D3D12_RESOURCE_DIMENSION dimension;
        DXGI_FORMAT format;
        UINT width;
        UINT height;
        UINT depth;
        UINT mips;
        UINT samples;

        DXGI_FORMAT clear_format;
        UINT clear_subresource;
        D3D12_BOX box;
        D3D12_CLEAR_DATA clear_data;

        UINT plane_count;
        uint64_t expected_values[2];

        UINT flags;
    }
    tests[] =
    {
        /* Trivial case, one subresource */
        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 1, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, UINT_MAX, {},
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 1, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, UINT_MAX, {},
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u }, RT_FLAG | UAV_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 1, 1, 1, DXGI_FORMAT_UNKNOWN, UINT_MAX, {},
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u }, RT_FLAG | UAV_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 1, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, UINT_MAX,
                { 2, 3, 0, 10, 15, 1 },
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u, 0 }, RT_FLAG | UAV_FLAG },

        /* Multiple mips and array layers */
        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 8, 5, 1, DXGI_FORMAT_R8G8B8A8_UNORM, UINT_MAX, {},
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 8, 5, 1, DXGI_FORMAT_R8G8B8A8_UNORM, UINT_MAX, {},
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u }, RT_FLAG | UAV_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 8, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, UINT_MAX,
                { 2, 3, 0, 10, 15, 1 },
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 8, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, UINT_MAX,
                { 2, 3, 0, 10, 15, 1 },
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u }, RT_FLAG | UAV_FLAG },

        /* Box with multiple mip levels is technically banned because all
         * subresources must have the same size, but works on native anyway */
        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 8, 5, 1, DXGI_FORMAT_R8G8B8A8_UNORM, UINT_MAX,
                { 2, 3, 0, 10, 15, 1 },
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u }, RT_FLAG | UAV_FLAG },

        /* Single subresource in multi-subresource image */
        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 8, 5, 1, DXGI_FORMAT_R8G8B8A8_UNORM, 11, {},
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u }, RT_FLAG | UAV_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 8, 5, 1, DXGI_FORMAT_R8G8B8A8_UNORM, 11,
                { 1, 2, 0, 3, 4, 1 },
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u }, RT_FLAG | UAV_FLAG },

        /* Format reinterpretation and typeless formats */
        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R32_TYPELESS,
                16, 16, 1, 1, 1, DXGI_FORMAT_R32_UINT, UINT_MAX, {},
                { .Uints = { 0xf00ba2 } }, 1, { 0x00f00ba2 }, RT_FLAG | UAV_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R32_UINT,
                16, 16, 1, 1, 1, DXGI_FORMAT_R32_FLOAT, UINT_MAX, {},
                { .Floats = { 3.0f } }, 1, { 0x40400000u }, RT_FLAG | UAV_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 1, 1, 1, DXGI_FORMAT_R32_UINT, UINT_MAX, {},
                { .Uints = { 0xf00ba2 } }, 1, { 0x00f00ba2 }, RT_FLAG | UAV_FLAG },

        /* Test 1D image */
        { D3D12_RESOURCE_DIMENSION_TEXTURE1D, DXGI_FORMAT_R16G16_UNORM,
                32, 1, 1, 4, 1, DXGI_FORMAT_R16G16_UNORM, UINT_MAX, {},
                { .Floats = { 0.33f, 0.66f } }, 1, { 0xa8f5547bu }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE1D, DXGI_FORMAT_R16G16_UNORM,
                32, 1, 1, 4, 1, DXGI_FORMAT_R16G16_UNORM, UINT_MAX, {},
                { .Floats = { 0.33f, 0.66f } }, 1, { 0xa8f5547bu }, RT_FLAG | UAV_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE1D, DXGI_FORMAT_R16G16_UNORM,
                32, 1, 1, 4, 1, DXGI_FORMAT_R16G16_UNORM, 0,
                { 8, 0, 0, 22, 1, 1 },
                { .Floats = { 0.33f, 0.66f } }, 1, { 0xa8f5547bu }, RT_FLAG | UAV_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE1D, DXGI_FORMAT_R16G16_UNORM,
                32, 1, 1, 4, 1, DXGI_FORMAT_R32_UINT, UINT_MAX, {},
                { .Uints = { 0xdeadbeef } }, 1, { 0xdeadbeef }, RT_FLAG | UAV_FLAG },

        /* Test 3D image */
        { D3D12_RESOURCE_DIMENSION_TEXTURE3D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 8, 4, 5, 1, DXGI_FORMAT_R8G8B8A8_UNORM, UINT_MAX, {},
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } }, 1, { 0xffa85400u }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE3D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 8, 4, 5, 1, DXGI_FORMAT_R8G8B8A8_UNORM, UINT_MAX, {},
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } }, 1, { 0xffa85400u }, RT_FLAG | UAV_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE3D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 8, 4, 5, 1, DXGI_FORMAT_R8G8B8A8_UNORM, 1,
                { 3, 2, 1, 6, 4, 2 },
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } }, 1, { 0xffa85400u }, RT_FLAG | UAV_FLAG },

        /* Compressed formats */
        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_BC1_TYPELESS,
                64, 32, 1, 1, 1, DXGI_FORMAT_BC1_UNORM, UINT_MAX, {},
                { .Bytes = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                             0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff} },
                1, { 0x7766554433221100ull }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_BC1_TYPELESS,
                64, 32, 1, 1, 1, DXGI_FORMAT_BC1_UNORM, UINT_MAX,
                { 8, 12, 0, 44, 28, 1 },
                { .Bytes = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                             0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff} },
                1, { 0x7766554433221100ull }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_BC2_TYPELESS,
                64, 32, 1, 1, 1, DXGI_FORMAT_BC2_UNORM, UINT_MAX, {},
                { .Bytes = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                             0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff} },
                1, { 0x7766554433221100ull, 0xffeeddccbbaa9988ull }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_BC3_TYPELESS,
                64, 32, 1, 1, 1, DXGI_FORMAT_BC3_UNORM, UINT_MAX, {},
                { .Bytes = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                             0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff} },
                1, { 0x7766554433221100ull, 0xffeeddccbbaa9988ull }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_BC4_TYPELESS,
                64, 32, 1, 1, 1, DXGI_FORMAT_BC4_UNORM, UINT_MAX, {},
                { .Bytes = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                             0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff} },
                1, { 0x7766554433221100ull }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_BC5_TYPELESS,
                64, 32, 1, 1, 1, DXGI_FORMAT_BC5_UNORM, UINT_MAX, {},
                { .Bytes = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                             0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff} },
                1, { 0x7766554433221100ull, 0xffeeddccbbaa9988ull }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_BC6H_TYPELESS,
                64, 32, 1, 1, 1, DXGI_FORMAT_BC6H_UF16, UINT_MAX, {},
                { .Bytes = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                             0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff} },
                1, { 0x7766554433221100ull, 0xffeeddccbbaa9988ull }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_BC7_TYPELESS,
                64, 32, 1, 1, 1, DXGI_FORMAT_BC7_UNORM, UINT_MAX, {},
                { .Bytes = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                             0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff} },
                1, { 0x7766554433221100ull, 0xffeeddccbbaa9988ull }, 0u },

        /* Depth and depth-stencil formats */
        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R32_TYPELESS,
                16, 16, 1, 1, 1, DXGI_FORMAT_D32_FLOAT, UINT_MAX, {},
                { .Floats = { 0.5f } }, 1, { 0x3f000000 }, DS_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R24G8_TYPELESS,
                16, 16, 1, 1, 1, DXGI_FORMAT_D24_UNORM_S8_UINT, UINT_MAX, {},
                { .Uints = { 0x3f800000, 0xfe } }, 2, { 0xffffff, 0xfe }, DS_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R16_TYPELESS,
                16, 16, 1, 1, 1, DXGI_FORMAT_D16_UNORM, UINT_MAX, {},
                { .Floats = { 0.66f } }, 1, { 0xa8f5 }, DS_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R24G8_TYPELESS,
                16, 16, 1, 1, 1, DXGI_FORMAT_D24_UNORM_S8_UINT, 0, {},
                { .Uints = { 0x3f800000, 0xfe } }, 2, { 0xffffff, 0 }, DS_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R24G8_TYPELESS,
                16, 16, 1, 1, 1, DXGI_FORMAT_D24_UNORM_S8_UINT, 1, {},
                { .Uints = { 0x3f800000, 0xfe } }, 2, { 0, 0xfe }, DS_FLAG },

        /* Multisampled images */
        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 1, 1, 4, DXGI_FORMAT_R8G8B8A8_UNORM, UINT_MAX, {},
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u }, RT_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 1, 1, 4, DXGI_FORMAT_R8G8B8A8_UNORM, UINT_MAX,
                { 1, 2, 0, 5, 8, 1 },
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u }, RT_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                16, 16, 1, 1, 4, DXGI_FORMAT_R32_UINT, UINT_MAX, {},
                { .Uints = { 0xdeadbeef } }, 1, { 0xdeadbeef }, RT_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R32_TYPELESS,
                16, 16, 1, 1, 1, DXGI_FORMAT_D32_FLOAT, UINT_MAX, {},
                { .Floats = { 0.5f } }, 1, { 0x3f000000 }, DS_FLAG },

        /* Test planar format quirks. */
        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_NV12,
                40, 30, 1, 1, 1, DXGI_FORMAT_NV12, UINT_MAX, {},
                { .Uints = { 0x11, 0x22, 0x33 } }, 2, { 0x11, 0x3322 }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_NV12,
                40, 30, 1, 1, 1, DXGI_FORMAT_NV12, 0,
                { 20, 10, 0, 36, 22, 1 },
                { .Uints = { 0x11, 0x22, 0x33 } }, 2, { 0x11, 0 }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_NV12,
                40, 30, 1, 1, 1, DXGI_FORMAT_NV12, 1,
                { 20, 10, 0, 36, 22, 1 },
                { .Uints = { 0x11, 0x22, 0x33 } }, 2, { 0, 0x3322 }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_NV12,
                40, 30, 1, 1, 1, DXGI_FORMAT_NV12, UINT_MAX, {},
                { .Uints = { 0x11, 0x22, 0x33 } }, 2, { 0x11, 0x3322 }, RT_FLAG | UAV_FLAG },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_NV12,
                40, 30, 1, 1, 1, DXGI_FORMAT_NV12, UINT_MAX,
                { 20, 10, 0, 36, 22, 1 },
                { .Uints = { 0x11, 0x22, 0x33 } }, 2, { 0x11, 0x3322 }, 0u },

        /* Exercise tiled copy path on large images */
        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_R8G8B8A8_UNORM,
                512, 512, 1, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, UINT_MAX,
                { 16, 8, 0, 496, 504, 1 },
                { .Floats = { 0.0f, 0.33f, 0.66f, 1.0f } },
                1, { 0xffa85400u }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE3D, DXGI_FORMAT_R8G8B8A8_TYPELESS,
                128, 128, 128, 1, 1, DXGI_FORMAT_R8G8B8A8_UINT, UINT_MAX, {},
                { .Uints = { 1, 2, 3, 4 } }, 1, { 0x04030201u }, 0u },

        { D3D12_RESOURCE_DIMENSION_TEXTURE2D, DXGI_FORMAT_BC1_TYPELESS,
                1024, 768, 1, 1, 1, DXGI_FORMAT_BC1_UNORM, UINT_MAX, {},
                { .Bytes = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                             0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff} },
                1, { 0x7766554433221100ull }, 0u },
    };

    if (queue_type == D3D12_COMMAND_LIST_TYPE_COMPUTE)
    {
        if (!init_compute_test_context(&context))
            return;
    }
    else
    {
        memset(&context_desc, 0, sizeof(context_desc));
        context_desc.no_pipeline = true;
        context_desc.no_render_target = true;
        context_desc.no_root_signature = true;

        if (!init_test_context(&context, &context_desc))
            return;
    }

    memset(&async_commands, 0, sizeof(async_commands));
    hr = ID3D12Device_CheckFeatureSupport(context.device, D3D12_FEATURE_ASYNC_COMMANDS, &async_commands, sizeof(async_commands));

    if (FAILED(hr) || async_commands.Impl == D3D12_ASYNC_COMMANDS_IMPL_NOT_SUPPORTED)
    {
        skip("Async commands not supported.\n");
        destroy_test_context(&context);
        return;
    }

    descriptor_heap = create_gpu_descriptor_heap(context.device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 4096);

    hr = ID3D12Device_QueryInterface(context.device, &IID_ID3D12Device16, (void **)&device16);
    ok(hr == S_OK, "Failed to query ID3D12Device16, hr %d.\n", (int)hr);

    hr = ID3D12GraphicsCommandList_QueryInterface(context.list, &IID_ID3D12GraphicsCommandList12, (void **)&list12);
    ok(hr == S_OK, "Failed to query ID3D12GraphicsCommandList12, hr %d.\n", (int)hr);

    memset(&barrier, 0, sizeof(barrier));
    barrier.NumBarriers = 1u;
    barrier.Type = D3D12_BARRIER_TYPE_TEXTURE;
    barrier.pTextureBarriers = &texture_barrier;

    for (i = 0; i < ARRAY_SIZE(tests); i++)
    {
        const struct test_t *test = &tests[i];

        /* Compute queue can technicaly clear MSAA, but we have no way to
         * resolve the image without a custom shader, so don't bother */
        if (test->samples > 1u && queue_type != D3D12_COMMAND_LIST_TYPE_DIRECT)
            continue;

        vkd3d_test_set_context("Test %u", i);

        /* Clear format needs to be compatible with resource format */
        cast_format = test->clear_format && test->clear_format != test->format &&
                !format_is_typeless(test->format);

        memset(&heap_properties, 0, sizeof(heap_properties));
        heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;

        memset(&resource_desc, 0, sizeof(resource_desc));
        resource_desc.Dimension = test->dimension;
        resource_desc.Format = test->format;
        resource_desc.Width = test->width;
        resource_desc.Height = test->height;
        resource_desc.DepthOrArraySize = test->depth;
        resource_desc.MipLevels = test->mips;
        resource_desc.SampleDesc.Count = test->samples;
        resource_desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
        resource_desc.Flags = test->flags;

        hr = ID3D12Device16_CreateCommittedResource3(device16, &heap_properties,
                D3D12_HEAP_FLAG_NONE, &resource_desc, D3D12_BARRIER_LAYOUT_COPY_DEST,
                NULL, NULL, cast_format ? 1 : 0, cast_format ? &test->clear_format : NULL,
                &IID_ID3D12Resource, (void **)&resource);
        ok(hr == S_OK, "Failed to create resource, hr %#x.\n", (int)hr);

        if (FAILED(hr))
            continue;

        if (test->samples > 1u)
        {
            resource_desc.SampleDesc.Count = 1;

            hr = ID3D12Device16_CreateCommittedResource3(device16, &heap_properties,
                    D3D12_HEAP_FLAG_NONE, &resource_desc, D3D12_BARRIER_LAYOUT_RESOLVE_DEST,
                    NULL, NULL, 0, NULL, &IID_ID3D12Resource, (void **)&resolve_resource);
            ok(hr == S_OK, "Failed to create resolve resource, hr %#x.\n", (int)hr);
        }
        else
        {
            resolve_resource = resource;
        }

        use_box = test->box.back != 0;

        memset(&clear_desc, 0, sizeof(clear_desc));
        clear_desc.pTexture = resource;
        clear_desc.Format = test->clear_format;
        clear_desc.SubresourceIndex = test->clear_subresource;
        clear_desc.ClearValue = test->clear_data;

        if (use_box)
            clear_desc.pRegion = &test->box;

        ID3D12GraphicsCommandList12_SetDescriptorHeaps(list12, 1, &descriptor_heap);
        ID3D12GraphicsCommandList12_ClearTextureSubresources(list12, 1, &clear_desc);

        memset(&texture_barrier, 0, sizeof(texture_barrier));
        texture_barrier.pResource = resource;
        texture_barrier.Subresources.IndexOrFirstMipLevel = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        texture_barrier.SyncBefore = D3D12_BARRIER_SYNC_COPY;
        texture_barrier.AccessBefore = D3D12_BARRIER_ACCESS_COPY_DEST;
        texture_barrier.LayoutBefore = D3D12_BARRIER_LAYOUT_COPY_DEST;

        if (test->samples > 1u)
        {
            texture_barrier.SyncAfter = D3D12_BARRIER_SYNC_RESOLVE;
            texture_barrier.AccessAfter = D3D12_BARRIER_ACCESS_RESOLVE_SOURCE;
            texture_barrier.LayoutAfter = D3D12_BARRIER_LAYOUT_RESOLVE_SOURCE;

            ID3D12GraphicsCommandList12_Barrier(list12, 1, &barrier);

            for (z = 0; z < test->depth; z++)
            {
                D3D12_RESOLVE_MODE resolve_mode = format_is_depth_stencil(test->format)
                        ? D3D12_RESOLVE_MODE_MIN : D3D12_RESOLVE_MODE_AVERAGE;

                ID3D12GraphicsCommandList12_ResolveSubresourceRegion(list12, resolve_resource, z,
                        0, 0, resource, z, NULL, test->format, resolve_mode);
            }

            texture_barrier.pResource = resolve_resource;
            texture_barrier.SyncBefore = D3D12_BARRIER_SYNC_RESOLVE;
            texture_barrier.AccessBefore = D3D12_BARRIER_ACCESS_RESOLVE_DEST;
            texture_barrier.LayoutBefore = D3D12_BARRIER_LAYOUT_RESOLVE_DEST;
        }

        texture_barrier.SyncAfter = D3D12_BARRIER_SYNC_COPY;
        texture_barrier.AccessAfter = D3D12_BARRIER_ACCESS_COPY_SOURCE;
        texture_barrier.LayoutAfter = D3D12_BARRIER_LAYOUT_COPY_SOURCE;

        ID3D12GraphicsCommandList12_Barrier(list12, 1, &barrier);

        layers = test->dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D ? 1u : test->depth;

        for (p = 0; p < test->plane_count; p++)
        {
            format_size = format_size_planar(test->clear_format ? test->clear_format : test->format, p);
            format_subsample_log2(test->format, p, &subsample_x, &subsample_y);

            subsample_x = (1u << subsample_x) * format_block_width(test->format);
            subsample_y = (1u << subsample_y) * format_block_height(test->format);

            for (l = 0; l < layers; l++)
            {
                for (m = 0; m < test->mips; m++)
                {
                    uint32_t subresource_idx = m + test->mips * (l + p * layers);

                    depth = test->dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D
                            ? max(test->depth >> m, 1u) : 1u;

                    get_texture_readback_with_command_list(resolve_resource, subresource_idx,
                            &rb, context.queue, context.list);

                    for (z = 0; z < depth; z++)
                    {
                        for (y = 0; y < max(test->height / (subsample_y << m), 1u); y++)
                        {
                            for (x = 0; x < max(test->width / (subsample_x << m), 1u); x++)
                            {
                                const struct uvec4 *got_vec4;
                                struct uvec4 expected_vec4;
                                uint64_t expected;
                                uint64_t got;

                                expected = test->expected_values[p];

                                expected_vec4.x = (uint32_t)test->expected_values[0];
                                expected_vec4.y = (uint32_t)(test->expected_values[0] >> 32);
                                expected_vec4.z = (uint32_t)test->expected_values[1];
                                expected_vec4.w = (uint32_t)(test->expected_values[1] >> 32);

                                switch (format_size)
                                {
                                    case 1: got = get_readback_uint8(&rb, x, y); break;
                                    case 2: got = get_readback_uint16(&rb, x, y); break;
                                    case 4: got = get_readback_uint(&rb, x, y, z); break;
                                    case 8: got = get_readback_uint64(&rb, x, y); break;
                                    case 16: got_vec4 = get_readback_uvec4(&rb, x, y); break;
                                    default: ok(0, "Invalid format size.\n");
                                }

                                if (use_box && (x < (test->box.left / subsample_x) || x >= (test->box.right / subsample_x) ||
                                        y < (test->box.top / subsample_y) || y >= (test->box.bottom / subsample_y) ||
                                        z < test->box.front || z >= test->box.back))
                                    expected = 0;

                                if (test->clear_subresource != UINT_MAX && test->clear_subresource != subresource_idx)
                                    expected = 0;

                                if (format_size < 16)
                                {
                                    /* NV doesnt currently understand DXGI_FORMAT_UNKNOWN */
                                    bug_if(is_nvidia_windows_device(context.device) && !test->clear_format)
                                    ok(got == expected, "Got %"PRIx64", expected %"PRIx64" at (%u,%u,%u), "
                                            "plane %u, mip %u, layer %u (subresource %u).\n",
                                            got, expected, x, y, z, p, m, l, subresource_idx);
                                }
                                else
                                {
                                    ok(!memcmp(got_vec4, &expected_vec4, sizeof(*got_vec4)),
                                            "Got (%#x,%#x,%#x,%#x), expected (%#x,%#x,%#x,%#x) at (%u,%u,%u), "
                                            "plane %u, mip %u, layer %u (subresource %u).\n",
                                            got_vec4->x, got_vec4->y, got_vec4->z, got_vec4->w,
                                            expected_vec4.x, expected_vec4.y, expected_vec4.z, expected_vec4.w,
                                            x, y, z, p, m, l, subresource_idx);
                                }

                                /* Avoid spam if something doesn't work */
                                if (got != expected)
                                    goto skip_subresource;
                            }
                        }
                    }

skip_subresource:
                    release_resource_readback(&rb);
                    reset_command_list(context.list, context.allocator);
                }
            }
        }

        if (resolve_resource != resource)
            ID3D12Resource_Release(resolve_resource);

        ID3D12Resource_Release(resource);
    }
    vkd3d_test_set_context(NULL);

    ID3D12DescriptorHeap_Release(descriptor_heap);
    ID3D12GraphicsCommandList12_Release(list12);
    ID3D12Device16_Release(device16);

    destroy_test_context(&context);
#undef RT_FLAG
#undef DS_FLAG
#undef UAV_FLAG
}

void test_clear_texture_subresources_graphics(void)
{
    test_clear_texture_subresources(D3D12_COMMAND_LIST_TYPE_DIRECT);
}

void test_clear_texture_subresources_compute(void)
{
    test_clear_texture_subresources(D3D12_COMMAND_LIST_TYPE_COMPUTE);
}
