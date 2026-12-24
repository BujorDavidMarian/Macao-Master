#include "MacaoMaster/MacaoBombCollar/MacaoCollarProfile.h"
#include "Engine/SkeletalMesh.h"

const FMacaoCollarFit& UMacaoCollarProfile::GetFitFor(const USkeletalMesh* Mesh) const
{
    for (const TPair<TObjectPtr<USkeletalMesh>, FMacaoCollarFit>& Pair : Fits)
    {
        if (Mesh && Pair.Key == Mesh) return Pair.Value;
    }
    return DefaultFit;
}
