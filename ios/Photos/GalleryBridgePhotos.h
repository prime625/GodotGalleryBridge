#ifndef GALLERY_BRIDGE_PHOTOS_H
#define GALLERY_BRIDGE_PHOTOS_H

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// Completion is delivered on the main queue.
/// On success, asset_identifier is the PHAsset localIdentifier.
typedef void (^GBPhotoSaveCompletion)(
    BOOL success,
    NSString * _Nullable asset_identifier,
    NSError * _Nullable error
);

/// Saves encoded PNG/JPEG bytes into Photos. If album_name is non-empty,
/// adds the new asset to an album with that title (creating it if needed).
/// Requires Photos read/write authorization.
void GBSaveImageToPhotos(
    NSData *image_data,
    NSString *album_name,
    GBPhotoSaveCompletion completion
);

/// Requests read/write Photos authorization. The completion runs on main queue.
void GBRequestPhotoLibraryAccess(
    void (^completion)(BOOL granted, NSError * _Nullable error)
);

NS_ASSUME_NONNULL_END

#endif
