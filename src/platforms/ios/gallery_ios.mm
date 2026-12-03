#include "gallery_ios.h"

#import <Foundation/Foundation.h>
@import Photos;
@import UIKit;

#include <godot_cpp/variant/char_string.hpp>

using namespace godot;

namespace {

NSString *to_ns_string(const String &p_value) {
    CharString utf8 = p_value.utf8();
    NSString *value = [NSString stringWithUTF8String:utf8.get_data()];
    return value != nil ? value : @"";
}

void complete_on_main(std::function<void(Dictionary)> p_completion, Dictionary p_result) {
    dispatch_async(dispatch_get_main_queue(), ^{
        p_completion(p_result);
    });
}

void request_photos_access(void (^p_completion)(BOOL, NSError *)) {
    if (@available(iOS 14.0, *)) {
        PHAuthorizationStatus status =
            [PHPhotoLibrary authorizationStatusForAccessLevel:PHAccessLevelReadWrite];

        if (status == PHAuthorizationStatusAuthorized || status == PHAuthorizationStatusLimited) {
            dispatch_async(dispatch_get_main_queue(), ^{ p_completion(YES, nil); });
            return;
        }
        if (status == PHAuthorizationStatusDenied || status == PHAuthorizationStatusRestricted) {
            NSError *error = [NSError errorWithDomain:@"GodotGalleryBridge.Photos"
                                                  code:1
                                              userInfo:@{NSLocalizedDescriptionKey:
                                                  @"Photos access was denied or restricted."}];
            dispatch_async(dispatch_get_main_queue(), ^{ p_completion(NO, error); });
            return;
        }

        [PHPhotoLibrary requestAuthorizationForAccessLevel:PHAccessLevelReadWrite
                                                   handler:^(PHAuthorizationStatus new_status) {
            BOOL granted = new_status == PHAuthorizationStatusAuthorized ||
                           new_status == PHAuthorizationStatusLimited;
            NSError *error = nil;
            if (!granted) {
                error = [NSError errorWithDomain:@"GodotGalleryBridge.Photos"
                                             code:2
                                         userInfo:@{NSLocalizedDescriptionKey:
                                             @"Photos access was not granted."}];
            }
            dispatch_async(dispatch_get_main_queue(), ^{ p_completion(granted, error); });
        }];
    } else {
        PHAuthorizationStatus status = [PHPhotoLibrary authorizationStatus];
        if (status == PHAuthorizationStatusAuthorized) {
            dispatch_async(dispatch_get_main_queue(), ^{ p_completion(YES, nil); });
            return;
        }
        if (status == PHAuthorizationStatusDenied || status == PHAuthorizationStatusRestricted) {
            NSError *error = [NSError errorWithDomain:@"GodotGalleryBridge.Photos"
                                                  code:1
                                              userInfo:@{NSLocalizedDescriptionKey:
                                                  @"Photos access was denied or restricted."}];
            dispatch_async(dispatch_get_main_queue(), ^{ p_completion(NO, error); });
            return;
        }
        [PHPhotoLibrary requestAuthorization:^(PHAuthorizationStatus new_status) {
            BOOL granted = new_status == PHAuthorizationStatusAuthorized;
            NSError *error = nil;
            if (!granted) {
                error = [NSError errorWithDomain:@"GodotGalleryBridge.Photos"
                                             code:2
                                         userInfo:@{NSLocalizedDescriptionKey:
                                             @"Photos access was not granted."}];
            }
            dispatch_async(dispatch_get_main_queue(), ^{ p_completion(granted, error); });
        }];
    }
}

} // namespace

namespace godot {

bool ios_gallery_is_available() {
    return true;
}

void ios_gallery_save_image(
    const PackedByteArray &p_image_data,
    const String &p_album,
    const String &p_filename,
    const String &p_mime_type,
    std::function<void(Dictionary)> p_completion
) {
    if (p_image_data.is_empty()) {
        Dictionary result;
        result["ok"] = false;
        result["error"] = "The encoded image data is empty.";
        complete_on_main(p_completion, result);
        return;
    }

    NSData *image_data = [NSData dataWithBytes:p_image_data.ptr()
                                         length:static_cast<NSUInteger>(p_image_data.size())];
    if (image_data == nil || image_data.length == 0 || [UIImage imageWithData:image_data] == nil) {
        Dictionary result;
        result["ok"] = false;
        result["error"] = "The supplied data is not a valid PNG or JPEG image.";
        complete_on_main(p_completion, result);
        return;
    }

    NSString *album_name = [to_ns_string(p_album)
        stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    NSString *filename = to_ns_string(p_filename);
    NSString *mime_type = to_ns_string(p_mime_type);
    BOOL should_add_to_album = album_name.length > 0;

    request_photos_access(^(BOOL granted, NSError *authorization_error) {
        if (!granted) {
            Dictionary result;
            result["ok"] = false;
            result["error"] = authorization_error.localizedDescription != nil
                ? String::utf8([authorization_error.localizedDescription UTF8String])
                : String("Photos permission was not granted.");
            p_completion(result);
            return;
        }

        PHAssetCollection *existing_album = nil;
        if (should_add_to_album) {
            PHFetchOptions *fetch_options = [[PHFetchOptions alloc] init];
            fetch_options.predicate = [NSPredicate predicateWithFormat:@"title == %@", album_name];
            PHFetchResult<PHAssetCollection *> *albums =
                [PHAssetCollection fetchAssetCollectionsWithType:PHAssetCollectionTypeAlbum
                                                         subtype:PHAssetCollectionSubtypeAny
                                                         options:fetch_options];
            existing_album = albums.firstObject;
        }

        __block NSString *asset_identifier = nil;
        [[PHPhotoLibrary sharedPhotoLibrary] performChanges:^{
            PHAssetCreationRequest *asset_request = [PHAssetCreationRequest creationRequestForAsset];
            PHAssetResourceCreationOptions *resource_options =
                [[PHAssetResourceCreationOptions alloc] init];
            resource_options.originalFilename = filename;
            [asset_request addResourceWithType:PHAssetResourceTypePhoto
                                          data:image_data
                                      options:resource_options];

            PHObjectPlaceholder *placeholder = asset_request.placeholderForCreatedAsset;
            asset_identifier = placeholder.localIdentifier;

            if (should_add_to_album && placeholder != nil) {
                PHAssetCollectionChangeRequest *album_request = nil;
                if (existing_album != nil) {
                    album_request = [PHAssetCollectionChangeRequest
                        changeRequestForAssetCollection:existing_album];
                } else {
                    album_request = [PHAssetCollectionChangeRequest
                        creationRequestForAssetCollectionWithTitle:album_name];
                }
                [album_request addAssets:@[placeholder]];
            }
        } completionHandler:^(BOOL success, NSError *save_error) {
            Dictionary result;
            result["ok"] = success;
            result["filename"] = String::utf8([filename UTF8String]);
            result["album"] = String::utf8([album_name UTF8String]);
            result["mime_type"] = String::utf8([mime_type UTF8String]);
            if (success && asset_identifier.length > 0) {
                result["asset_identifier"] = String::utf8([asset_identifier UTF8String]);
            } else {
                result["error"] = save_error.localizedDescription != nil
                    ? String::utf8([save_error.localizedDescription UTF8String])
                    : String("Photos could not complete the image save operation.");
            }
            complete_on_main(p_completion, result);
        }];
    });
}


void ios_gallery_save_video(
    const PackedByteArray &p_video_data,
    const String &p_album,
    const String &p_filename,
    std::function<void(Dictionary)> p_completion
) {
    if (p_video_data.is_empty()) {
        Dictionary result;
        result["ok"] = false;
        result["error"] = "The supplied video data is empty.";
        complete_on_main(p_completion, result);
        return;
    }

    NSData *video_data = [NSData dataWithBytes:p_video_data.ptr()
                                         length:static_cast<NSUInteger>(p_video_data.size())];
    if (video_data == nil || video_data.length == 0) {
        Dictionary result;
        result["ok"] = false;
        result["error"] = "Could not create NSData from the supplied MP4 data.";
        complete_on_main(p_completion, result);
        return;
    }

    NSString *album_name = [to_ns_string(p_album)
        stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    NSString *filename = to_ns_string(p_filename);
    if (![filename.lowercaseString hasSuffix:@".mp4"]) {
        filename = [[filename stringByDeletingPathExtension] stringByAppendingPathExtension:@"mp4"];
    }
    BOOL should_add_to_album = album_name.length > 0;

    request_photos_access(^(BOOL granted, NSError *authorization_error) {
        if (!granted) {
            Dictionary result;
            result["ok"] = false;
            result["error"] = authorization_error.localizedDescription != nil
                ? String::utf8([authorization_error.localizedDescription UTF8String])
                : String("Photos permission was not granted.");
            p_completion(result);
            return;
        }

        PHAssetCollection *existing_album = nil;
        if (should_add_to_album) {
            PHFetchOptions *fetch_options = [[PHFetchOptions alloc] init];
            fetch_options.predicate = [NSPredicate predicateWithFormat:@"title == %@", album_name];
            PHFetchResult<PHAssetCollection *> *albums =
                [PHAssetCollection fetchAssetCollectionsWithType:PHAssetCollectionTypeAlbum
                                                         subtype:PHAssetCollectionSubtypeAny
                                                         options:fetch_options];
            existing_album = albums.firstObject;
        }

        __block NSString *asset_identifier = nil;
        [[PHPhotoLibrary sharedPhotoLibrary] performChanges:^{
            PHAssetCreationRequest *asset_request = [PHAssetCreationRequest creationRequestForAsset];
            PHAssetResourceCreationOptions *resource_options =
                [[PHAssetResourceCreationOptions alloc] init];
            resource_options.originalFilename = filename;
            [asset_request addResourceWithType:PHAssetResourceTypeVideo
                                          data:video_data
                                      options:resource_options];

            PHObjectPlaceholder *placeholder = asset_request.placeholderForCreatedAsset;
            asset_identifier = placeholder.localIdentifier;

            if (should_add_to_album && placeholder != nil) {
                PHAssetCollectionChangeRequest *album_request = nil;
                if (existing_album != nil) {
                    album_request = [PHAssetCollectionChangeRequest
                        changeRequestForAssetCollection:existing_album];
                } else {
                    album_request = [PHAssetCollectionChangeRequest
                        creationRequestForAssetCollectionWithTitle:album_name];
                }
                [album_request addAssets:@[placeholder]];
            }
        } completionHandler:^(BOOL success, NSError *save_error) {
            Dictionary result;
            result["ok"] = success;
            result["filename"] = String::utf8([filename UTF8String]);
            result["album"] = String::utf8([album_name UTF8String]);
            result["mime_type"] = "video/mp4";
            result["media_type"] = "video";
            if (success && asset_identifier.length > 0) {
                result["asset_identifier"] = String::utf8([asset_identifier UTF8String]);
            } else {
                result["error"] = save_error.localizedDescription != nil
                    ? String::utf8([save_error.localizedDescription UTF8String])
                    : String("Photos could not complete the video save operation.");
            }
            complete_on_main(p_completion, result);
        }];
    });
}

} // namespace godot
