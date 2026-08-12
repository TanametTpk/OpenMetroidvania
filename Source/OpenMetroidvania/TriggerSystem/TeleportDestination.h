#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TeleportDestination.generated.h"

class UArrowComponent;

/** Placeable marker that defines where a teleport fragment should move its player. */
UCLASS()
class OPENMETROIDVANIA_API ATeleportDestination final : public AActor
{
	GENERATED_BODY()

public:
	ATeleportDestination();

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Teleport",
		meta=(AllowPrivateAccess="true"))
	TObjectPtr<UArrowComponent> DestinationArrow;
};
