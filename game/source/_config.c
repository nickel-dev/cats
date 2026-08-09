#include <cats.h>

typedef enum asset_texture_id {
	ASSET_TEXTURE_TEST
} asset_texture_id_t;

static asset_descriptor_list_t _config_asset_texture_list = {
	1, (asset_descriptor_texture_t[]) {
		[ASSET_TEXTURE_TEST] = { "test.png", { 0 } }
	}
};

CATS_API asset_descriptor_list_t *
_config_asset_texture_list_get() {
	return &_config_asset_texture_list;
}