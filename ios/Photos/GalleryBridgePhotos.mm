#import "GalleryBridgePhotos.h"

#import <Photos/Photos.h>
#import <UIKit/UIKit.h>

static NSError *GBMakeError(NSInteger code, NSString *message) {
    return [NSError errorWithDomain:@"GodotGalleryBridge.Photos"
                               code:code
                           userInfo:@{ NSLocalizedDescriptionKey: message }];
}

static void GBComplete(
    GBPhotoSaveCompletion completion,
    BOOL success,
    NSString * _Nullable identifier,
    NSError * _Nullable error
) {
    dispatch_async(dispatch_get_main_queue(), ^{
        completion(success, identifier, error);
    });
}

void GBRequestPhotoLibraryAccess(
    void (^completion)(BOOL granted, NSError * _Nullable error)
) {
    PHAuthorizationStatus current =
        [PHPhotoLibrary authorizationStatusForAccessLevel:PHAccessLevelReadWrite];

    if (current == PHAuthorizationStatusAuthorized ||
        current == PHAuthorizationStatusLimited) {
        dispatch_async(dispatch_get_main_queue(), ^{
            completion(YES, nil);
        });
        return;
    }

    if (current == PHAuthorizationStatusDenied ||
        current == PHAuthorizationStatusRestricted) {
        dispatch_async(dispatch_get_main_queue(), ^{
            completion(NO, GBMakeError(1, @"Photos access was denied or restricted."));
        });
        return;
    }

    [PHPhotoLibrary requestAuthorizationForAccessLevel:PHAccessLevelReadWrite
                                               handler:^(PHAuthorizationStatus status) {
        BOOL granted = status == PHAuthorizationStatusAuthorized ||
                       status == PHAuthorizationStatusLimited;
        NSError *error = granted ? nil :
            GBMakeError(2, @"Photos access was not granted.");
        dispatch_async(dispatch_get_main_queue(), ^{
            completion(granted, error);
        });
    }];
}

void GBSaveImageToPhotos(
    NSData *image_data,
    NSString *album_name,
    GBPhotoSaveCompletion completion
) {
    if (image_data == nil || image_data.length == 0) {
        GBComplete(completion, NO, nil,
                   GBMakeError(3, @"The supplied image data is empty."));
        return;
    }

    UIImage *decoded_image = [UIImage imageWithData:image_data];
    if (decoded_image == nil) {
        GBComplete(completion, NO, nil,
                   GBMakeError(4, @"The supplied data is not a valid supported image."));
        return;
    }

    GBRequestPhotoLibraryAccess(^(BOOL granted, NSError *authorization_error) {
        if (!granted) {
            GBComplete(completion, NO, nil, authorization_error);
            return;
        }

        NSString *trimmed_album = [album_name stringByTrimmingCharactersInSet:
            [NSCharacterSet whitespaceAndNewlineCharacterSet]];
        BOOL has_album = trimmed_album.length > 0;

        __block NSString *created_asset_identifier = nil;
        __block NSError *change_error = nil;

        PHFetchResult<PHAssetCollection *> *matches = nil;
        if (has_album) {
            PHFetchOptions *options = [[PHFetchOptions alloc] init];
            options.predicate = [NSPredicate predicateWithFormat:@"title == %@", trimmed_album];
            matches = [PHAssetCollection fetchAssetCollectionsWithType:PHAssetCollectionTypeAlbum
                                                               subtype:PHAssetCollectionSubtypeAny
                                                               options:options];
        }

        PHAssetCollection *existing_album = matches.firstObject;

        [[PHPhotoLibrary sharedPhotoLibrary] performChanges:^{
            PHAssetChangeRequest *asset_request =
                [PHAssetChangeRequest creationRequestForAssetFromImageData:image_data options:nil];

            PHObjectPlaceholder *asset_placeholder = asset_request.placeholderForCreatedAsset;
            created_asset_identifier = asset_placeholder.localIdentifier;

            if (has_album) {
                PHAssetCollectionChangeRequest *album_request = nil;

                if (existing_album != nil) {
                    album_request =
                        [PHAssetCollectionChangeRequest changeRequestForAssetCollection:existing_album];
                } else {
                    album_request =
                        [PHAssetCollectionChangeRequest creationRequestForAssetCollectionWithTitle:trimmed_album];
                }

                if (album_request != nil && asset_placeholder != nil) {
                    [album_request addAssets:@[ asset_placeholder ]];
                }
            }
        } completionHandler:^(BOOL success, NSError *error) {
            change_error = error;
            if (success && created_asset_identifier.length > 0) {
                GBComplete(completion, YES, created_asset_identifier, nil);
            } else {
                NSError *final_error = change_error ?: GBMakeError(
                    5, @"Photos could not complete the image save operation."
                );
                GBComplete(completion, NO, nil, final_error);
            }
        }];
    });
}
