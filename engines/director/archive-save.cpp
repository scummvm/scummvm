/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/algorithm.h"
#include "common/memstream.h"
#include "common/savefile.h"
#include "common/util.h"
#include "common/config-manager.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/window.h"
#include "director/sprite.h"
#include "director/util.h"

#include "director/castmember/castmember.h"
#include "director/castmember/bitmap.h"
#include "director/castmember/text.h"
#include "director/castmember/palette.h"
#include "director/castmember/filmloop.h"


namespace Director {

bool RIFXArchive::writeToFile(Common::String filename, Movie *movie) {
	if (_rifxType == MKTAG('F', 'G', 'D', 'M') || _rifxType == MKTAG('F', 'G', 'D', 'C')) {
		warning("STUB: RIFXArchive::writeToFile(): saving Afterburner movies is not supported");
		return false;
	}

	// Refuse rather than silently lose runtime changes to members whose
	// writer can't re-serialize them for this version
	for (auto &it : *movie->getCasts()) {
		if (it._value->getArchive().get() == this && it._value->hasUnsavableChanges()) {
			warning("RIFXArchive::writeToFile(): not saving '%s': modified cast members would lose their changes", movie->getMacName().c_str());
			return false;
		}
	}

	// If the filename is empty, we save the movie with the name of the current movie
	if (filename.empty()) {
		filename = movie->getMacName();
	}

	// Normalise the name the same way the movie loader does, so the key 
	// the save is stored under matches the one used when the movie is later loaded by fileName.
	// Otherwise e.g. saving "C:\SCORES.DXR" and loading it back (which resolves
	// to "SCORES.DXR") would not find the saved file.
	Common::String saveFileName = g_director->getTargetName() + "-" + convertPath(filename);
	// Don't open the save file as compressed which doesn't support seeking
	Common::OutSaveFile *saveFile = g_engine->getSaveFileManager()->openForSaving(saveFileName, false);

	if (!saveFile) {
		warning("RIFXArchive::writeToFile: Failed to open file %s for saving", saveFileName.c_str());
		return false;
	}

	// Update the resources, their sizes and offsets
	Common::Array<Resource *> builtResources = rebuildResources(movie);
	// ignoring the startOffset
	// For RIFX stream, moreoffset = 0, we won't be writing macbinary
	// Don't need to allocate this much size in case 'junk' and 'free' resources are ignored
	// Or might need to allocate even more size if extra chunks are written
	_size = getArchiveSize(builtResources);
	saveFile->writeUint32LE(_metaTag); // The _metaTag is "RIFX" or "XFIR"

	// We need to recompute the chunk size here, to accommodate any resournce changes
	saveFile->writeUint32LE(getArchiveSize(builtResources) + 4);
	saveFile->writeUint32LE(_rifxType);	// e.g. "MV93", "MV95"

	switch (_rifxType) {
	case MKTAG('M', 'V', '9', '3'):
	case MKTAG('M', 'C', '9', '5'):
	case MKTAG('A', 'P', 'P', 'L'):
		writeMemoryMap(saveFile, builtResources);
		break;

	default:
		break;
	}

	Cast *cast = movie->getCast();
	ResourceMap castResMap = _types[MKTAG('C', 'A', 'S', 't')];

	for (auto &it : builtResources) {
		debugC(5, kDebugSaving, "RIFXArchive::writeToFile: writing resource '%s': index: %d, size: %d, offset = %d, index: %d",
			tag2str(it->tag), it->index, it->size, it->offset, it->index);

		switch (it->tag) {
		case MKTAG('R', 'I', 'F', 'X'):
		case MKTAG('X', 'F', 'I', 'R'):
			// meta resource
			break;

		case MKTAG('i', 'm', 'a', 'p'):
		case MKTAG('m', 'm', 'a', 'p'):
			// Already written
			break;

		case MKTAG('K', 'E', 'Y', '*'):
			writeKeyTable(saveFile, it->offset);
			break;

		case MKTAG('C', 'A', 'S', '*'):
			writeCast(saveFile, it->offset, it->libResourceId);
			break;

		case MKTAG('C', 'A', 'S', 't'):
			cast = movie->getCastByLibResourceID(it->libResourceId);
			cast->saveCastData(saveFile, it);
			break;

		case MKTAG('V', 'W', 'C', 'F'):
		case MKTAG('D', 'R', 'C', 'F'):
			// There is only one config resource, that is for the internal cast
			// The external casts don't have a config
			// movie->getCast() returns the internal cast
			cast = movie->getCast();
			if (cast->getConfigSize() == 0) {
				// Unsupported version (D10+): keep the original bytes
				debugC(7, kDebugSaving, "Saving resource %s as it is, without modification", tag2str(it->tag));
				saveFile->seek(it->offset, SEEK_SET);
				saveFile->writeUint32LE(it->tag);
				saveFile->writeUint32LE(it->size);
				saveFile->writeStream(getResource(it->tag, it->index));
			} else {
				cast->saveConfig(saveFile, it->offset, it->tag);
			}
			break;

		case MKTAG('V', 'W', 'S', 'C'):
			if (movie->getScore()->getVWSCResourceSize() == 0) {
				// The serializer can't handle this score (malformed detail
				// index or unsupported version); keep the original bytes
				warning("STUB: RIFXArchive::writeToFile(): score not serializable; keeping the original VWSC bytes");
				saveFile->seek(it->offset, SEEK_SET);
				saveFile->writeUint32LE(it->tag);
				saveFile->writeUint32LE(it->size);
				saveFile->writeStream(getResource(it->tag, it->index));
			} else {
				movie->getScore()->writeVWSCResource(saveFile, it->offset);
			}
			break;

		case MKTAG('B', 'I', 'T', 'D'):
		case MKTAG('S', 'T', 'X', 'T'):
		case MKTAG('C', 'L', 'U', 'T'):
		case MKTAG('S', 'C', 'V', 'W'):
			{
				CastMember *member = findResourceOwner(movie, it->tag, it->index);
				// The owner is not always the type the tag implies, e.g. a D4
				// script cast member owns its source text in an 'STXT'
				if (member) {
					if (it->tag == MKTAG('B', 'I', 'T', 'D') && member->_type == kCastBitmap) {
						((BitmapCastMember *)member)->writeBITDResource(saveFile, it->offset);
						continue;
					}
					if (it->tag == MKTAG('S', 'T', 'X', 'T') && (member->_type == kCastText || member->_type == kCastButton)) {
						((TextCastMember *)member)->writeSTXTResource(saveFile, it->offset);
						continue;
					}
					if (it->tag == MKTAG('C', 'L', 'U', 'T') && member->_type == kCastPalette) {
						((PaletteCastMember *)member)->writePaletteData(saveFile, it->offset);
						continue;
					}
					if (it->tag == MKTAG('S', 'C', 'V', 'W') && member->_type == kCastFilmLoop) {
						((FilmLoopCastMember *)member)->writeSCVWResource(saveFile, it->offset);
						continue;
					}
				}
			}
			// fall through

		default:
			debugC(7, kDebugSaving, "Saving resource %s as it is, without modification", tag2str(it->tag));
			saveFile->seek(it->offset, SEEK_SET);
			saveFile->writeUint32LE(it->tag);
			saveFile->writeUint32LE(it->size);
			saveFile->writeStream(getResource(it->tag, it->index));
			break;
		}
	}

	Common::DumpFile out;

	// Write the movie out, stored in dumpData
	if (saveFile) {
		saveFile->flush();
		debugC(3, kDebugSaving, "RIFXArchive::writeStream: Saved the movie as file %s", saveFileName.c_str());
	} else {
		warning("RIFXArchive::writeStream: Error saving the file %s", saveFileName.c_str());
	}
	// Add to search index
	((SavedArchive *)SearchMan.getArchive(kSavedFilesArchive))->_addFile(saveFileName);

	delete saveFile;
	for (auto it : builtResources) {
		delete it;
	}
	return true;
}

bool RIFXArchive::writeMemoryMap(Common::SeekableWriteStream *writeStream, Common::Array<Resource *> resources) {
	Resource mmap;

	for (auto it : resources) {
		if (it->tag == MKTAG('m', 'm', 'a', 'p')) {
			mmap = *it;
		}
	}

	writeStream->writeUint32LE(MKTAG('i', 'm', 'a', 'p')); // The "imap" resource
	writeStream->writeUint32LE(_imapLength);		// length of "imap" resource
	writeStream->writeUint32LE(_mapversion);		// "imap" version
	writeStream->writeUint32LE(mmap.offset);		// offset of the "mmap" resource
	writeStream->writeUint32LE(_version);

	writeStream->seek(mmap.offset);
	writeStream->writeUint32LE(MKTAG('m', 'm', 'a', 'p'));
	writeStream->writeUint32LE(mmap.size);

	writeStream->writeUint16LE(_mmapHeaderSize);
	writeStream->writeUint16LE(_mmapEntrySize);

	uint32 newResCount = resources.size();
	writeStream->writeUint32LE(newResCount + _totalCount - _resCount); // _totalCount - _resCount is the number of empty entries
	writeStream->writeUint32LE(newResCount);
	writeStream->seek(8, SEEK_CUR);		// In the original file, these 8 bytes are all 0xFF, so this will produce a diff

	// ID of the first 'free' resource, we don't make use of it
	writeStream->writeUint32LE(0);

	for (auto &it : resources) {
		debugC(3, kDebugSaving, "RIFXArchive::writeMemoryMap: Memory map entry: '%s', size: %d, offset: %08x, flags: %x, unk1: %x, nextFreeResourceID: %d",
			tag2str(it->tag), it->size, it->offset, it->flags, it->unk1, it->nextFreeResourceID);

		// Write down the tag, the size and offset of the current resource
		writeStream->writeUint32LE(it->tag);
		writeStream->writeUint32LE(it->size);
		writeStream->writeUint32LE(it->offset);

		// Currently ignoring flags, unk1 and nextFreeResourceID
		writeStream->writeUint16LE(it->flags);
		writeStream->writeUint16LE(it->unk1);
		writeStream->writeUint32LE(it->nextFreeResourceID);
	}

	return true;
}

bool RIFXArchive::writeAfterBurnerMap(Common::SeekableWriteStream *writeStream) {
	warning("RIFXArchive::writeAfterBurnerMap: STUB: Incomplete function, needs further changes, AfterBurnerMap not written");
	return false;

#if 0
	writeStream->writeUint32LE(MKTAG('F', 'v', 'e', 'r'));

	writeStream->writeUint32LE(_fverLength);
	uint32 start = writeStream->pos();

	writeStream->writeUint32LE(_afterBurnerVersion);
	uint32 end = writeStream->pos();

	if (end - start != _fverLength) {
		warning("RIFXArchive::writeAfterburnerMap(): Expected Fver of length %d but read %d bytes", _fverLength, end - start);
		writeStream->seek(start + _fverLength);
	}

	writeStream->writeUint32LE(MKTAG('F', 'c', 'd', 'r'));
	writeStream->writeUint32LE(_fcdrLength);
	writeStream->seek(_fcdrLength, SEEK_CUR);

	writeStream->writeUint32LE(MKTAG('A', 'B', 'M', 'P'));

	return true;
#endif
}

bool RIFXArchive::writeKeyTable(Common::SeekableWriteStream *writeStream, uint32 offset) {
	writeStream->seek(offset);

	uint32 numEntries = (getKeyTableResourceSize() - 12) / 12;

	writeStream->writeUint32LE(MKTAG('K', 'E', 'Y', '*'));
	writeStream->writeUint32LE(getKeyTableResourceSize());

	writeStream->writeUint16LE(_keyTableEntrySize);
	writeStream->writeUint16LE(_keyTableEntrySize2);
	writeStream->writeUint32LE(numEntries);
	writeStream->writeUint32LE(numEntries);

	debugC(3, kDebugSaving, "RIFXArchive::writeKeyTable: writing key table:");

	for (auto &childTag : _keyData) {
		KeyMap keyMap = childTag._value;

		for (auto &parentIndex : keyMap) {
			KeyArray keyArray = parentIndex._value;

			for (auto childIndex : keyArray) {
				debugC(3, kDebugSaving, "_keyData contains tag: %s, parentIndex: %d, childIndex: %d", tag2str(childTag._key), parentIndex._key, childIndex);
				writeStream->writeUint32LE(childIndex);
				writeStream->writeUint32LE(parentIndex._key);
				writeStream->writeUint32LE(childTag._key);
			}
		}
	}

	return true;
}

bool RIFXArchive::writeCast(Common::SeekableWriteStream *writeStream, uint32 offset, uint32 libResourceId) {
	writeStream->seek(offset);
	uint32 casSize = getCASResourceSize(libResourceId);

	uint castTag = MKTAG('C', 'A', 'S', 't');
	writeStream->writeUint32LE(MKTAG('C', 'A', 'S', '*'));
	writeStream->writeUint32LE(casSize);

	Common::HashMap<uint16, uint16> castIndexes;

	// We can't just write all the 'CASt' indices randomly, we have to sort them by castId
	// Since the order they appear matters, they are given castIds accordingly
	uint32 maxCastId = 0;
	for (auto &it : _types[castTag]) {
		if (it._value.libResourceId == libResourceId) {
			castIndexes[it._value.castId] = it._value.index;
			maxCastId = MAX(maxCastId, it._value.castId);
		}
	}

	debugC(5, kDebugSaving, "RIFXArchive::writeCast: Writing CAS* resource: size: %d, maxCastID: %d, libResourceID: %d", casSize, maxCastId, libResourceId);
	debugCN(5, kDebugSaving, "'CASt' indexes: [");
	for (uint32 i = 0; i <= maxCastId; i++) {
		uint32 castIndex = castIndexes.getValOrDefault(i, 0);
		// CAS* is a positional array: empty slots are written as 0
		writeStream->writeUint32BE(castIndex);
		if (castIndex)
			debugCN(5, kDebugSaving, (i == 0 ? "%d" : ", %d"), castIndex);
	}
	debugC(5, kDebugSaving, "]");

	return true;
}

Common::Array<Resource *> RIFXArchive::rebuildResources(Movie *movie) {
	// Currently handled Resource types:
	// imap		// BITD
	// mmap		// CLUT
	// RIFX		// STXT
	// KEY*		// SCVW (filmloop)
	// CAS*		// VWCF
	// CASt
	// SCVW
	// 'RTE0', 'RTE1', 'RTE2'

	// First we'll have to update the _types table to include all the newly added
	// cast members, and their 'CASt' resources
	Cast *cast = nullptr;
	ResourceMap &castResMap = _types[MKTAG('C', 'A', 'S', 't')];

	// Iterate over all the casts
	for (auto it : *(movie->getCasts())) {
		cast = it._value;

		// Iterate over all the loaded members of the cast to check for new cast members
		for (auto jt : *(cast->_loadedCast)) {
			// If the index is -1, that means the cast member is new or duplicated
			if (jt._value->_index == -1) {
				Resource *res = nullptr;
				uint16 targetCastId = jt._value->getID() - cast->_castArrayStart;

				// Checking if the castId already exists in the CASt resources
				for (auto castRes : castResMap) {
					if (castRes._value.castId == targetCastId) {
						res = &castRes._value;
					}
				}

				if (!res) {
					// If the castId is new, create a new resource
					// Assigning the next available index to the resource
					uint16 newResIndex = _resources.size();
					res = &castResMap[newResIndex];
					res->tag = MKTAG('C', 'A', 'S', 't');
					res->accessed = true;

					res->libResourceId = cast->_libResourceId;
					res->index = newResIndex;
					res->castId = jt._value->getID() - cast->_castArrayStart;
					_resources.push_back(res);

					// Clone the child resources that are re-serialized from
					// their owning member's state: the duplicate must not
					// share them with its source
					res->children.clear();
					for (auto child : jt._value->_children) {
						if (child.tag == MKTAG('S', 'T', 'X', 'T') || child.tag == MKTAG('B', 'I', 'T', 'D') ||
								child.tag == MKTAG('C', 'L', 'U', 'T') || child.tag == MKTAG('S', 'C', 'V', 'W')) {
							uint16 childIndex = _resources.size();
							Resource &newChild = _types[child.tag][childIndex];
							newChild = child;
							newChild.index = childIndex;
							_resources.push_back(&newChild);
							child.index = childIndex;
						}
						res->children.push_back(child);
					}

					for (const auto &child : res->children) {
						_keyData[child.tag][res->index].push_back(child.index);
						_keyTableUsedCount += 1;
						_keyTableEntryCount += 1;
					}

					debugC(5, kDebugSaving, "RIFXArchive::rebuildResources(): new 'CASt' resource added");
				} else {
					// The castId is not new, overwrite the key data of the previous cast
					for (const auto &child : res->children) {
						// Remove the data of the previous (removed) 'CASt'
						int8 count = _keyData[child.tag][res->index].size();
						_keyData[child.tag][res->index].clear();
						_keyTableUsedCount -= count;
						_keyTableEntryCount -= count;
					}

					res->children = jt._value->_children;

					for (const auto &child : res->children) {
						_keyData[child.tag][res->index].push_back(child.index);
						_keyTableUsedCount += 1;
						_keyTableEntryCount += 1;
					}
				}
			}
		}
	}

	// TODO: Then we'll need to see if there are any other newly added resources
	// Now when you use `duplicate`, say BitmapCastMember, the cast member is duplicated
	// but its children resources are not, meaning the duplicated BitmapCastMember is also loaded from the same 'BITD' resource
	// So it is not necessary to duplicate the 'BITD' resource
	// However, in case an entirely new cast member is added, say a filmloop is recorded, then that requires a new 'SCVW' resource
	// Same goes for if a new cast is added to the movie
	// Ignoring that for now

	// Next step is to recalculate the sizes and the offsets of all the resources

	// Since the first 3 resources are determined (RIFX, imap and mmap)
	// (the mmap doesn't need to be the third resource, but for simplicity, it's better there)
	// We'll start writing after that RIFX header, mmap and imap resources
	// The first 12 bytes are metaTag ('RIFX'), size of file, and RIFX type ('MV93', 'MV95', etc.)
	// The +8 bytes are to account for the header and size
	uint32 currentSize = 12 + (getImapSize() + 8) + (getMmapSize() + 8);

	// need to make a new resources array, because we need the old offsets as well as new ones
	Common::Array<Resource *> builtResources;

	for (auto it: _resources) {
		builtResources.push_back(new Resource(it));
	}

	uint32 resSize = 0;
	for (auto &it : builtResources) {
		switch (it->tag) {
		case MKTAG('R', 'I', 'F', 'X'):
		case MKTAG('X', 'F', 'I', 'R'):
			// only one resource only
			// Size will be determined after all other sizes have been calculated
			it->offset = 0;
			break;

		case MKTAG('i', 'm', 'a', 'p'):
			// one resource only
			it->size = getImapSize();
			it->offset = 12;		// First 12 bytes are reserved for metaTag ('RIFX'), size of file, and RIFX type ('MV93', 'MV95', etc.)
			break;

		case MKTAG('m', 'm', 'a', 'p'):
			// one resource only
			it->size = getMmapSize();
			it->offset = 12 + (getImapSize() + 8);	// The +8 is to account for header and size
			break;

		case MKTAG('C', 'A', 'S', 't'):
			{
				cast = movie->getCastByLibResourceID(it->libResourceId);
				// The castIds of cast members start from _castArrayStart
				CastMember *target = cast->getCastMember(it->castId + cast->_castArrayStart);

				if (target && !cast->keepOriginalCastBytes(target)) {
					resSize = target->getCastResourceSize();
					it->size = resSize;		// getCastResourceSize returns size without header and size
				} else {
					// Members without a version-capable writer keep the original bytes
					resSize = it->size;
				}
				it->offset = currentSize;
				currentSize += resSize + 8;
			}
			break;

		case MKTAG('C', 'A', 'S', '*'):
			// Currently handling only movies with one 'CAS*' resource, i.e. only one cast
			resSize = getCASResourceSize(it->libResourceId);	// getCASResourceSize() returns size without header and size
			it->size = resSize;
			it->offset = currentSize;
			currentSize += resSize + 8;
			break;

		case MKTAG('K', 'E', 'Y', '*'):
			resSize = getKeyTableResourceSize();
			it->size = resSize;
			it->offset = currentSize;
			currentSize += resSize + 8;
			break;

		case MKTAG('V', 'W', 'C', 'F'):
		case MKTAG('D', 'R', 'C', 'F'):
			{
				// Only one config resource per movie
				// No need to update the key mapping
				cast = movie->getCast();
				resSize = cast->getConfigSize();

				it->offset = currentSize;

				if (resSize == 0) {
					// Unsupported Director version: keep the original size
					resSize = it->size;
				} else {
					it->size = resSize;
				}

				currentSize += resSize + 8;			// getConfigSize() doesn't include header and size
			}
			break;

		case MKTAG('S', 'T', 'X', 'T'):
			{
				CastMember *member = findResourceOwner(movie, it->tag, it->index);
				if (member && (member->_type == kCastText || member->_type == kCastButton)) {
					resSize = ((TextCastMember *)member)->getSTXTResourceSize();
					it->size = resSize;
				} else {
					// Kept verbatim; see the matching case in writeToFile()
					resSize = it->size;
				}

				it->offset = currentSize;
				currentSize += resSize + 8;
			}
			break;

		case MKTAG('C', 'L', 'U', 'T'):
			{
				CastMember *member = findResourceOwner(movie, it->tag, it->index);
				if (member && member->_type == kCastPalette) {
					resSize = ((PaletteCastMember *)member)->getPaletteDataSize();
					it->size = resSize;
				} else {
					resSize = it->size;
				}

				it->offset = currentSize;
				currentSize += resSize + 8;
			}
			break;

		case MKTAG('B', 'I', 'T', 'D'):
			{
				CastMember *member = findResourceOwner(movie, it->tag, it->index);
				if (member && member->_type == kCastBitmap) {
					resSize = ((BitmapCastMember *)member)->getBITDResourceSize();
					it->size = resSize;
				} else {
					resSize = it->size;
				}

				it->offset = currentSize;
				currentSize += resSize + 8;
			}
			break;

		case MKTAG('S', 'C', 'V', 'W'):
			{
				CastMember *member = findResourceOwner(movie, it->tag, it->index);
				if (member && member->_type == kCastFilmLoop) {
					resSize = ((FilmLoopCastMember *)member)->getSCVWResourceSize();
					it->size = resSize;
				} else {
					resSize = it->size;
				}

				it->offset = currentSize;
				currentSize += resSize + 8;
			}
			break;

		case MKTAG('V', 'W', 'S', 'C'):
			resSize = movie->getScore()->getVWSCResourceSize();
			if (resSize == 0) {
				// Not serializable; the original bytes are kept (see writeToFile())
				resSize = it->size;
			}
			it->size = resSize;
			it->offset = currentSize;
			currentSize += resSize + 8;		// The size doesn't include the header and the size entry
			break;

		case MKTAG('f', 'r', 'e', 'e'):
		case MKTAG('j', 'u', 'n', 'k'):
			// These resources do not hold any data
			it->size = 0;

			// We could just ignore these and not write them at all
			it->offset = currentSize;
			currentSize += 8;
			break;

		default:
			it->offset = currentSize;
			currentSize += it->size + 8;		// This size doesn't include the header and size entry
			break;

		}
		debugC(3, kDebugSaving, "Rebuild RIFX resource index %d: '%s', %d bytes @ 0x%08x (%d), flags: %x unk1: %x nextFreeResourceId: %d",
			it->index, tag2str(it->tag), it->size, it->offset, it->offset, it->flags, it->unk1, it->nextFreeResourceID);
	}

	// Now that all sizes have been updated, we can safely calculate the overall archive size
	for (auto &it : builtResources) {
		if (it->tag == MKTAG('R', 'I', 'F', 'X') || it->tag == MKTAG('X', 'F', 'I', 'R')) {
			it->size = getArchiveSize(builtResources) + 4;
		}
	}

	return builtResources;
}

uint32 RIFXArchive::getImapSize() {
	// The length of imap doesn't change
	// This is the length without header and size
	return _imapLength;
}

uint32 RIFXArchive::getMmapSize() {
	// The headers: 24 bytes and and 20 bytes per resources
	return 24 + 20 * _resources.size();
}

uint32 RIFXArchive::getArchiveSize(Common::Array<Resource *> resources) {
	// This will be called after updating the size of all the resources
	uint32 size = 0;

	for (auto it : resources) {
		if (it->tag != MKTAG('R', 'I', 'F', 'X') && it->tag != MKTAG('X', 'F', 'I', 'R')) {
			size += it->size + 8;		// The 8 is to account for the header and size
		}
	}
	return size;
}

uint32 RIFXArchive::getCASResourceSize(uint32 libResourceID) {
	uint castTag = MKTAG('C', 'A', 'S', 't');
	uint32 maxCastId = 0;

	// maxCastId is the basically the number of cast members present in the cast
	// This is the number of entries present in the 'CAS*' resource
	for (auto &it : _types[castTag]) {
		if (it._value.libResourceId == libResourceID) {
			maxCastId = MAX(maxCastId, it._value.castId);
		}
	}

	return (maxCastId + 1) * 4;
}

uint32 RIFXArchive::getKeyTableResourceSize() {
	// 12 bytes of header + 12 * number of entries
	uint32 size = 0;
	for (auto &childTag : _keyData) {
		KeyMap keyMap = childTag._value;

		for (auto &parentIndex : keyMap) {
			KeyArray keyArray = parentIndex._value;

			size += keyArray.size() * 12u;
		}
	}
	return size + 12u;
}

void dumpFile(Common::String fileName, uint32 id, uint32 tag, byte *dumpData, uint32 dumpSize) {
	debug("dumpFile():: dumping file %s, resource: %s (id: %d)", fileName.c_str(), tag2str(tag), id);
	Common::DumpFile out;
	Common::String fname = Common::String::format("./dumps/%d-%s-%s", id, tag2str(tag), fileName.c_str());

	// Write the movie out, stored in dumpData
	if (out.open(Common::Path(fname), true)) {
		out.write(dumpData, dumpSize);
		out.flush();
		out.close();
	} else {
		warning("RIFXArchive::writeStream: Error saving the file %s", fname.c_str());
	}
}

uint32 RIFXArchive::findParentIndex(uint32 tag, uint16 index) {
	// We have to find the parent
	// Look into the keyData, for all parents of resource tag
	// If the parent contains this resource's index, that's our parent
	for (auto &it : _keyData[tag]) {
		for (auto &kt : it._value) {
			if (kt == index) {
				return it._key;
			}
		}
	}

	warning("RIFXArchive::findParentIndex: The parent for resource: %s, index: %d, was not found", tag2str(tag), index);
	return kNoParent;
}

// Resolves the cast member owning a child resource (BITD, STXT, CLUT,
// SCVW); nullptr when the parent or member is missing
CastMember *RIFXArchive::findResourceOwner(Movie *movie, uint32 tag, uint16 index) {
	uint32 parentIndex = findParentIndex(tag, index);
	if (parentIndex == kNoParent)
		return nullptr;

	ResourceMap &castResMap = _types[MKTAG('C', 'A', 'S', 't')];
	if (!castResMap.contains(parentIndex))
		return nullptr;

	const Resource &parent = castResMap[parentIndex];
	Cast *cast = movie->getCastByLibResourceID(parent.libResourceId);
	return cast ? cast->getCastMember(parent.castId + cast->_castArrayStart) : nullptr;
}

SavedArchive::SavedArchive(const Common::String &target) {
	_target = target;
	Common::StringArray saveFileList = g_engine->getSaveFileManager()->listSavefiles(target + "-*");

	debugC(3, kDebugLoading, "DirectorEngine:: loadSaveFiles: Loading save files");
	for (auto &saveFileName : saveFileList) {
		_addFile(saveFileName);
	}
}

bool SavedArchive::hasFile(const Common::Path &path) const {
	return (_files.find(path.toString()) != _files.end());
}

int SavedArchive::listMembers(Common::ArchiveMemberList &list) const {
	int count = 0;

	for (FileMap::const_iterator i = _files.begin(); i != _files.end(); ++i) {
		list.push_back(Common::ArchiveMemberList::value_type(new Common::GenericArchiveMember(i->_key, *this)));
		++count;
	}

	return count;
}

const Common::ArchiveMemberPtr SavedArchive::getMember(const Common::Path &path) const {
	if (!hasFile(path))
		return Common::ArchiveMemberPtr();

	return Common::ArchiveMemberPtr(new Common::GenericArchiveMember(path, *this));
}

Common::SeekableReadStream *SavedArchive::createReadStreamForMember(const Common::Path &path) const {
	FileMap::const_iterator fDesc = _files.find(path.toString());
	if (fDesc == _files.end())
		return nullptr;

	// Buffer the save file data into memory.
	// We have to do this because openForLoading will return a stream backed by a
	// FSNode, and subsequently calling openForSaving on the same file will cause
	// that stream to become completely empty. RIFXArchive::writeToFile needs to
	// be able to read from that stream while saving!
	Common::SeekableReadStream *stream = g_engine->getSaveFileManager()->openForLoading(fDesc->_value);
	if (!stream)
		return nullptr;

	byte *data = (byte *)calloc(stream->size(), sizeof(byte));
	stream->read(data, stream->size());
	Common::MemoryReadStream *result = new Common::MemoryReadStream(data, stream->size(), DisposeAfterUse::YES);
	delete stream;
	return result;
}

// SaveFileManager has a flat namespace. Encode the directory separately
// so Lingo can enumerate the original names even after a restart.
Common::String SavedArchive::directoryPrefix(Common::String path) const {
	path.replace('\\', '/');
	while (!path.empty() && (path.lastChar() == '/' || (g_director->_dirSeparator == ':' && path.lastChar() == ':')))
		path.deleteLastChar();
	if (path.empty() || path.lastChar() == ':')
		return Common::String();

	path.toLowercase();
	Common::String prefix = _target + "-@";
	for (uint i = 0; i < path.size(); ++i)
		prefix += Common::String::format("%02x", (byte)path[i]);
	return prefix + "@";
}

void SavedArchive::addDirectory(const Common::String &path) {
	Common::String prefix = directoryPrefix(path);
	if (!prefix.empty() && !_directories.contains(prefix))
		_directories[prefix] = FileMap();
}

bool SavedArchive::hasDirectory(const Common::String &path) const {
	return _directories.contains(directoryPrefix(path));
}

bool SavedArchive::listDirectory(const Common::String &path, Common::StringArray &names) const {
	auto dir = _directories.find(directoryPrefix(path));
	if (dir == _directories.end())
		return false;

	for (const auto &entry : dir->_value)
		names.push_back(entry._key);
	Common::sort(names.begin(), names.end());
	return true;
}

bool SavedArchive::resolveFile(const Common::String &path, Common::String &filename, Common::String &leaf) const {
	uint split = path.rfind(g_director->_dirSeparator);
	if (split == Common::String::npos)
		return false;

	Common::String prefix = directoryPrefix(path.substr(0, split + 1));
	auto dir = _directories.find(prefix);
	if (dir == _directories.end())
		return false;

	// An empty filename indicates an invalid leaf in a virtual directory.
	// Never fall back to the flat save namespace in that case.
	leaf = path.substr(split + 1);
	if (leaf.empty() || leaf.contains('/') || leaf.contains('\\') || leaf.contains(':'))
		filename.clear();
	else
		filename = dir->_value.getValOrDefault(leaf, prefix + leaf + ".txt");
	return true;
}

static bool splitSaveName(const Common::String &fileName, uint start, Common::String &prefix, Common::String &name) {
	if (fileName.size() <= start || fileName[start] != '@' || !fileName.hasSuffixIgnoreCase(".txt"))
		return false;
	uint end = fileName.find('@', start + 1);
	if (end == Common::String::npos || end + 5 >= fileName.size())
		return false;
	uint hexLength = end - start - 1;
	if (!hexLength || hexLength % 2)
		return false;
	for (uint i = start + 1; i < end; ++i) {
		if (!Common::isXDigit(fileName[i]))
			return false;
	}
	prefix = fileName.substr(0, end + 1);
	name = fileName.substr(end + 1, fileName.size() - end - 5);
	return true;
}

void SavedArchive::removeFile(const Common::String &fileName) {
	Common::String prefix, name;
	if (splitSaveName(fileName, _target.size() + 1, prefix, name)) {
		_directories[prefix].erase(name);
		return;
	}
	_files.erase(convertPath(fileName.substr(_target.size() + 1)));
}

bool SavedArchive::_addFile(const Common::String &fileName) {
	Common::String prefix, name;
	if (splitSaveName(fileName, _target.size() + 1, prefix, name)) {
		_directories[prefix][name] = fileName;
		return true;
	}

	// Derive the original file name from the save file name
	// Save files are named target_name-save_filename
	// Normalise it with convertPath.
	Common::String origFileName = convertPath(fileName.substr(_target.size() + 1));
	if (!_files.contains(origFileName)) {
		debugC(3, kDebugLoading, "Found save file: %s -> %s", fileName.c_str(), fileName.c_str());

		_files[origFileName] = fileName;
		return true;
	}
	return false;
}

} // End of namespace Director
