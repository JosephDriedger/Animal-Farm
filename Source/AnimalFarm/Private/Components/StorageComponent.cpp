#include "Components/StorageComponent.h"

UStorageComponent::UStorageComponent()
{
	Capacity = 30;
	StorageName = NSLOCTEXT("Storage", "DefaultName", "Storage");
}
