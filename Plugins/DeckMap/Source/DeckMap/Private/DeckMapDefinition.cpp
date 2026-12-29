#include "DeckMapDefinition.h"

#include "DeckMapGeometry.h"
#include "DeckMapLog.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Text/GameTextSettings.h"

UDeckMapDefinition::UDeckMapDefinition()
{
	// Palette of the ship plan editor's room types, pushed towards a readable dark-screen look.
	const FLinearColor Luxury(0.95f, 0.72f, 0.38f);
	const FLinearColor Garden(0.45f, 0.82f, 0.45f);
	const FLinearColor Crew(0.32f, 0.78f, 0.80f);
	const FLinearColor Medical(0.55f, 0.85f, 0.95f);
	const FLinearColor Technical(0.95f, 0.52f, 0.22f);
	const FLinearColor Power(0.98f, 0.82f, 0.20f);
	const FLinearColor Circulation(0.62f, 0.68f, 0.78f);
	const FLinearColor Vertical(0.80f, 0.80f, 0.92f);
	const FLinearColor Metro(0.66f, 0.50f, 0.95f);
	const FLinearColor Base(0.30f, 0.95f, 0.65f);

	TypeColors.Add(TEXT("suite"), Luxury);
	TypeColors.Add(TEXT("salon_vitre"), Luxury * 0.9f);
	TypeColors.Add(TEXT("bar"), FLinearColor(0.92f, 0.45f, 0.55f));
	TypeColors.Add(TEXT("hall"), Luxury * 0.75f);
	TypeColors.Add(TEXT("observatoire"), FLinearColor(0.55f, 0.65f, 1.0f));
	TypeColors.Add(TEXT("jardin"), Garden);
	TypeColors.Add(TEXT("cabine"), Crew);
	TypeColors.Add(TEXT("refectoire"), Crew * 0.85f);
	TypeColors.Add(TEXT("sanitaires"), Crew * 0.7f);
	TypeColors.Add(TEXT("cuisine"), FLinearColor(0.85f, 0.85f, 0.45f));
	TypeColors.Add(TEXT("infirmerie"), Medical);
	TypeColors.Add(TEXT("base"), Base);
	TypeColors.Add(TEXT("technique"), Technical);
	TypeColors.Add(TEXT("electrique"), Power);
	TypeColors.Add(TEXT("conduit"), Technical * 0.7f);
	TypeColors.Add(TEXT("echelle"), Technical * 0.8f);
	TypeColors.Add(TEXT("coursive"), Circulation);
	TypeColors.Add(TEXT("couloir"), Circulation * 0.9f);
	TypeColors.Add(TEXT("sas"), Circulation * 1.1f);
	TypeColors.Add(TEXT("escalier"), Vertical);
	TypeColors.Add(TEXT("ascenseur"), Vertical);
	TypeColors.Add(TEXT("gare"), Metro);
	TypeColors.Add(TEXT("voie"), Metro * 0.6f);
	TypeColors.Add(TEXT("section"), FLinearColor(0.18f, 0.24f, 0.32f));
	TypeColors.Add(TEXT("exterieur"), FLinearColor(0.20f, 0.30f, 0.50f));
	TypeColors.Add(TEXT("existant"), FLinearColor(0.45f, 0.48f, 0.52f));
	for (TPair<FName, FLinearColor>& Pair : TypeColors)
	{
		Pair.Value.A = 1.f;
	}

	OutlineOnlyTypes = { TEXT("vide") };
	GroundTypes = { TEXT("section") };
	ClosedLinkKinds = { TEXT("verrou"), TEXT("secret") };
	HiddenLinkKinds = { TEXT("secret") };
	LinkKindExtraCost.Add(TEXT("conduit"), 15.f);
	LinkKindExtraCost.Add(TEXT("eva"), 40.f);
	LinkKindExtraCost.Add(TEXT("metro"), -1.f); // the train is faster than walking the same distance
}

FPrimaryAssetId UDeckMapDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("DeckMapDefinition"), GetFName());
}

#if WITH_EDITOR
void UDeckMapDefinition::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(FDeckMapDeck, FloorZ))
	{
		SortDecks();
	}
}
#endif

void UDeckMapDefinition::SortDecks()
{
	Decks.StableSort([](const FDeckMapDeck& A, const FDeckMapDeck& B) { return A.FloorZ < B.FloorZ; });
}

// ---------------------------------------------------------------------------------------------
// Import

namespace
{
	double GetNum(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, double Default)
	{
		double Value = Default;
		if (Obj.IsValid() && Obj->HasTypedField<EJson::Number>(Field))
		{
			Value = Obj->GetNumberField(Field);
		}
		return Value;
	}

	FString GetStr(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field)
	{
		FString Value;
		if (Obj.IsValid() && Obj->HasTypedField<EJson::String>(Field))
		{
			Value = Obj->GetStringField(Field);
		}
		return Value;
	}

	bool GetBool(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field)
	{
		return Obj.IsValid() && Obj->HasTypedField<EJson::Boolean>(Field) && Obj->GetBoolField(Field);
	}

	void AddZoneFromString(const FString& TagName, FGameplayTagContainer& Out)
	{
		if (TagName.IsEmpty())
		{
			return;
		}
		const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(*TagName), false);
		if (Tag.IsValid())
		{
			Out.AddTag(Tag);
		}
		else
		{
			UE_LOG(LogDeckMap, Warning, TEXT("Plan import: unknown zone tag %s"), *TagName);
		}
	}
}

bool UDeckMapDefinition::ImportFromPlanJson(const FString& JsonText, FString& OutReport)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutReport = TEXT("Not a valid JSON document.");
		UE_LOG(LogDeckMap, Error, TEXT("%s: plan import failed: %s"), *GetName(), *OutReport);
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* DeckValues = nullptr;
	if (!Root->TryGetArrayField(TEXT("decks"), DeckValues) || !DeckValues)
	{
		OutReport = TEXT("No 'decks' array: is this a plan editor export?");
		UE_LOG(LogDeckMap, Error, TEXT("%s: plan import failed: %s"), *GetName(), *OutReport);
		return false;
	}

	Modify();

	// World mapping from origin_world_cm (only meaningful for real-scale decks, not overviews).
	const TArray<TSharedPtr<FJsonValue>>* Origin = nullptr;
	if (!bImportOverview && Root->TryGetArrayField(TEXT("origin_world_cm"), Origin) && Origin && Origin->Num() == 3)
	{
		WorldOrigin = FVector((*Origin)[0]->AsNumber(), (*Origin)[1]->AsNumber(), (*Origin)[2]->AsNumber());
		bHasWorldMapping = true;
		WorldUnitsPerPlanUnit = 100.f;
	}

	Decks.Reset();
	StaticMarks.Reset();
	TSet<FName> ImportedRooms;
	int32 RoomCount = 0;

	for (const TSharedPtr<FJsonValue>& DeckValue : *DeckValues)
	{
		const TSharedPtr<FJsonObject> DeckObj = DeckValue.IsValid() ? DeckValue->AsObject() : nullptr;
		if (!DeckObj.IsValid())
		{
			continue;
		}

		const FName DeckId(*GetStr(DeckObj, TEXT("id")));
		const bool bOverview = GetBool(DeckObj, TEXT("overview"));
		const bool bWanted = ImportDeckIds.Num() > 0 ? ImportDeckIds.Contains(DeckId) : (bOverview == bImportOverview);
		if (!bWanted)
		{
			continue;
		}

		FDeckMapDeck& Deck = Decks.AddDefaulted_GetRef();
		Deck.Id = DeckId;
		Deck.Name = GameText::FromTables(GetStr(DeckObj, TEXT("name")));
		Deck.FloorZ = static_cast<float>(GetNum(DeckObj, TEXT("z"), 0.0));
		if (const FGameplayTag* Zone = DeckZones.Find(DeckId))
		{
			Deck.DefaultZone = *Zone;
		}

		const TArray<TSharedPtr<FJsonValue>>* RoomValues = nullptr;
		if (DeckObj->TryGetArrayField(TEXT("rooms"), RoomValues) && RoomValues)
		{
			for (const TSharedPtr<FJsonValue>& RoomValue : *RoomValues)
			{
				const TSharedPtr<FJsonObject> R = RoomValue.IsValid() ? RoomValue->AsObject() : nullptr;
				if (!R.IsValid())
				{
					continue;
				}

				FDeckMapRoom& Room = Deck.Rooms.AddDefaulted_GetRef();
				Room.Id = FName(*GetStr(R, TEXT("id")));
				Room.Name = GameText::FromTables(GetStr(R, TEXT("name")));
				Room.Type = FName(*GetStr(R, TEXT("type")));
				Room.Shape = DeckMapGeometry::ShapeFromString(GetStr(R, TEXT("shape")));
				Room.Position = FVector2D(GetNum(R, TEXT("x"), 0.0), GetNum(R, TEXT("y"), 0.0));
				Room.Size = FVector2D(FMath::Max(0.1, GetNum(R, TEXT("w"), 4.0)), FMath::Max(0.1, GetNum(R, TEXT("h"), 4.0)));
				Room.Rotation = static_cast<float>(GetNum(R, TEXT("rot"), 0.0));
				Room.Thickness = static_cast<float>(GetNum(R, TEXT("t"), 4.0));
				Room.Sweep = static_cast<float>(GetNum(R, TEXT("sweep"), 90.0));
				Room.Span = FMath::Max(1, static_cast<int32>(GetNum(R, TEXT("span"), 1.0)));
				Room.Stage = static_cast<int32>(GetNum(R, TEXT("stage"), -1.0));
				Room.bHiddenUntilRevealed = GetBool(R, TEXT("secret"));
				Room.Notes = FText::FromString(GetStr(R, TEXT("notes")));

				// Zones: the import settings win, then a "zone" field (string or array) in the plan.
				if (const FGameplayTagContainer* Zones = RoomZones.Find(Room.Id))
				{
					Room.Zones = *Zones;
				}
				else
				{
					AddZoneFromString(GetStr(R, TEXT("zone")), Room.Zones);
					const TArray<TSharedPtr<FJsonValue>>* ZoneArray = nullptr;
					if (R->TryGetArrayField(TEXT("zones"), ZoneArray) && ZoneArray)
					{
						for (const TSharedPtr<FJsonValue>& Z : *ZoneArray)
						{
							AddZoneFromString(Z.IsValid() ? Z->AsString() : FString(), Room.Zones);
						}
					}
				}

				if (const TSoftObjectPtr<UDeckMapDefinition>* Detail = RoomDetailMaps.Find(Room.Id))
				{
					Room.DetailMap = *Detail;
				}

				ImportedRooms.Add(Room.Id);
				++RoomCount;
			}
		}

		const TArray<TSharedPtr<FJsonValue>>* MarkValues = nullptr;
		if (DeckObj->TryGetArrayField(TEXT("marks"), MarkValues) && MarkValues)
		{
			for (const TSharedPtr<FJsonValue>& MarkValue : *MarkValues)
			{
				const TSharedPtr<FJsonObject> M = MarkValue.IsValid() ? MarkValue->AsObject() : nullptr;
				if (!M.IsValid() || GetStr(M, TEXT("id")).IsEmpty())
				{
					continue; // anonymous marks are editor notes ("PlayerStart actuel...")
				}
				FDeckMapStaticMark& Mark = StaticMarks.AddDefaulted_GetRef();
				Mark.Id = FName(*GetStr(M, TEXT("id")));
				Mark.DeckId = DeckId;
				Mark.Location = FVector2D(GetNum(M, TEXT("x"), 0.0), GetNum(M, TEXT("y"), 0.0));
				Mark.Kind = FName(*GetStr(M, TEXT("kind")));
				Mark.Label = GameText::FromTables(GetStr(M, TEXT("label")));
				Mark.bHiddenUntilRevealed = true;
			}
		}
	}

	Links.Reset();
	const TArray<TSharedPtr<FJsonValue>>* LinkValues = nullptr;
	if (Root->TryGetArrayField(TEXT("links"), LinkValues) && LinkValues)
	{
		for (const TSharedPtr<FJsonValue>& LinkValue : *LinkValues)
		{
			const TSharedPtr<FJsonObject> L = LinkValue.IsValid() ? LinkValue->AsObject() : nullptr;
			if (!L.IsValid())
			{
				continue;
			}
			const FName From(*GetStr(L, TEXT("a")));
			const FName To(*GetStr(L, TEXT("b")));
			if (!ImportedRooms.Contains(From) || !ImportedRooms.Contains(To))
			{
				continue; // link of another map
			}
			FDeckMapLink& Link = Links.AddDefaulted_GetRef();
			Link.Id = FName(*GetStr(L, TEXT("id")));
			Link.From = From;
			Link.To = To;
			Link.Kind = FName(*GetStr(L, TEXT("kind")));
			Link.bOneWay = GetBool(L, TEXT("oneway"));
		}
	}

	SortDecks();
	MarkPackageDirty();

	OutReport = FString::Printf(TEXT("%d decks, %d rooms, %d links, %d marks"), Decks.Num(), RoomCount, Links.Num(), StaticMarks.Num());
	UE_LOG(LogDeckMap, Log, TEXT("%s: plan imported (%s)"), *GetName(), *OutReport);
	return Decks.Num() > 0;
}

void UDeckMapDefinition::ImportFromPlanFile()
{
	FString Path = PlanFile.FilePath;
	if (FPaths::IsRelative(Path))
	{
		Path = FPaths::Combine(FPaths::ProjectDir(), Path);
	}

	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Path))
	{
		UE_LOG(LogDeckMap, Error, TEXT("%s: cannot read plan file %s"), *GetName(), *Path);
		return;
	}
	FString Report;
	ImportFromPlanJson(Text, Report);
}

// ---------------------------------------------------------------------------------------------
// Queries

const FDeckMapRoom* UDeckMapDefinition::FindRoom(FName RoomId, int32* OutDeckIndex) const
{
	if (RoomId.IsNone())
	{
		return nullptr;
	}
	for (int32 d = 0; d < Decks.Num(); ++d)
	{
		for (const FDeckMapRoom& Room : Decks[d].Rooms)
		{
			if (Room.Id == RoomId)
			{
				if (OutDeckIndex)
				{
					*OutDeckIndex = d;
				}
				return &Room;
			}
		}
	}
	return nullptr;
}

bool UDeckMapDefinition::GetRoomRef(FName RoomId, FDeckMapRoomRef& OutRoom) const
{
	int32 DeckIndex = INDEX_NONE;
	const FDeckMapRoom* Room = FindRoom(RoomId, &DeckIndex);
	if (!Room)
	{
		OutRoom = FDeckMapRoomRef();
		return false;
	}
	OutRoom.RoomId = Room->Id;
	OutRoom.Name = Room->Name;
	OutRoom.Type = Room->Type;
	OutRoom.Zones = GetRoomZones(*Room, DeckIndex);
	OutRoom.DeckIndex = DeckIndex;
	OutRoom.DeckName = Decks[DeckIndex].Name;
	return true;
}

FGameplayTagContainer UDeckMapDefinition::GetRoomZones(const FDeckMapRoom& Room, int32 DeckIndex) const
{
	if (Room.Zones.Num() > 0)
	{
		return Room.Zones;
	}
	FGameplayTagContainer Result;
	if (Decks.IsValidIndex(DeckIndex) && Decks[DeckIndex].DefaultZone.IsValid())
	{
		Result.AddTag(Decks[DeckIndex].DefaultZone);
	}
	return Result;
}

bool UDeckMapDefinition::RoomMatchesZone(const FDeckMapRoom& Room, int32 DeckIndex, const FGameplayTag& Zone) const
{
	if (!Zone.IsValid())
	{
		return false;
	}
	for (const FGameplayTag& RoomZone : GetRoomZones(Room, DeckIndex))
	{
		// Room inside the zone (power cut of Zone.Quarter on Zone.Quarter.Deck1),
		// or the zone inside the room (Zone.Food.ColdStorage on an overview's "Zone.Food" room).
		if (RoomZone.MatchesTag(Zone) || Zone.MatchesTag(RoomZone))
		{
			return true;
		}
	}
	return false;
}

FName UDeckMapDefinition::FindRoomForZone(const FGameplayTag& Zone, int32* OutDeckIndex) const
{
	if (!Zone.IsValid())
	{
		return NAME_None;
	}

	// 0 = exact, 1 = room is a parent of the zone (deepest wins), 2 = room inside the zone.
	int32 BestRank = MAX_int32;
	int32 BestDepth = -1;
	FName Best = NAME_None;
	int32 BestDeck = INDEX_NONE;

	for (int32 d = 0; d < Decks.Num(); ++d)
	{
		for (const FDeckMapRoom& Room : Decks[d].Rooms)
		{
			// Only the room's own zones: a whole deck's default zone should not swallow a precise zone.
			const FGameplayTagContainer Zones = Room.Zones.Num() > 0 ? Room.Zones : GetRoomZones(Room, d);
			const bool bOwnZones = Room.Zones.Num() > 0;
			for (const FGameplayTag& RoomZone : Zones)
			{
				int32 Rank = MAX_int32;
				int32 Depth = 0;
				if (RoomZone == Zone)
				{
					Rank = bOwnZones ? 0 : 3;
				}
				else if (Zone.MatchesTag(RoomZone))
				{
					Rank = bOwnZones ? 1 : 4;
					FString S = RoomZone.ToString();
					Depth = S.Len();
				}
				else if (RoomZone.MatchesTag(Zone))
				{
					Rank = bOwnZones ? 2 : 5;
				}

				if (Rank < BestRank || (Rank == BestRank && Depth > BestDepth))
				{
					BestRank = Rank;
					BestDepth = Depth;
					Best = Room.Id;
					BestDeck = d;
				}
			}
		}
	}

	if (OutDeckIndex)
	{
		*OutDeckIndex = BestDeck;
	}
	return Best;
}

int32 UDeckMapDefinition::FindDeckAtHeight(float Height) const
{
	int32 Found = Decks.Num() > 0 ? 0 : INDEX_NONE;
	for (int32 d = 0; d < Decks.Num(); ++d)
	{
		if (Decks[d].FloorZ <= Height + 0.5f)
		{
			Found = d;
		}
	}
	return Found;
}

FName UDeckMapDefinition::FindRoomAt(const FVector2D& PlanPoint, int32 DeckIndex) const
{
	if (!Decks.IsValidIndex(DeckIndex))
	{
		return NAME_None;
	}

	// Smallest room containing the point (a cabin inside a section wins over the section).
	FName Best = NAME_None;
	double BestArea = TNumericLimits<double>::Max();
	FDeckMapOutline Outline;
	for (int32 d = 0; d <= DeckIndex; ++d)
	{
		for (const FDeckMapRoom& Room : Decks[d].Rooms)
		{
			if (d + Room.Span - 1 < DeckIndex || OutlineOnlyTypes.Contains(Room.Type))
			{
				continue;
			}
			DeckMapGeometry::BuildOutline(Room, Outline);
			if (DeckMapGeometry::ContainsPoint(Outline, PlanPoint))
			{
				const double Area = Room.Size.X * Room.Size.Y;
				if (Area < BestArea)
				{
					BestArea = Area;
					Best = Room.Id;
				}
			}
		}
	}
	return Best;
}

bool UDeckMapDefinition::WorldToPlan(const FVector& World, FVector2D& OutPlan, float& OutHeight) const
{
	if (!bHasWorldMapping || WorldUnitsPerPlanUnit <= KINDA_SMALL_NUMBER)
	{
		return false;
	}
	const FVector Local = (World - WorldOrigin) / WorldUnitsPerPlanUnit;
	OutPlan = FVector2D(Local.X, Local.Y);
	OutHeight = static_cast<float>(Local.Z);
	return true;
}

FVector2D UDeckMapDefinition::GetRoomAnchor(const FDeckMapRoom& Room) const
{
	FDeckMapOutline Outline;
	DeckMapGeometry::BuildOutline(Room, Outline);
	return DeckMapGeometry::GetAnchor(Room, Outline);
}

bool UDeckMapDefinition::ResolveAnchor(const FDeckMapAnchor& Anchor, FName& OutRoom, int32& OutDeck, FVector2D& OutPlan) const
{
	OutRoom = NAME_None;
	OutDeck = INDEX_NONE;

	if (!Anchor.RoomId.IsNone())
	{
		if (const FDeckMapRoom* Room = FindRoom(Anchor.RoomId, &OutDeck))
		{
			OutRoom = Room->Id;
			OutPlan = GetRoomAnchor(*Room);
			return true;
		}
	}

	if (Anchor.Zone.IsValid())
	{
		const FName RoomId = FindRoomForZone(Anchor.Zone, &OutDeck);
		if (const FDeckMapRoom* Room = FindRoom(RoomId))
		{
			OutRoom = RoomId;
			OutPlan = GetRoomAnchor(*Room);
			return true;
		}
	}

	if (Anchor.bUseWorldLocation)
	{
		float Height = 0.f;
		if (WorldToPlan(Anchor.WorldLocation, OutPlan, Height))
		{
			OutDeck = FindDeckAtHeight(Height);
			OutRoom = FindRoomAt(OutPlan, OutDeck);
			// Only placed when it is really on this map.
			return !OutRoom.IsNone();
		}
	}
	return false;
}

FLinearColor UDeckMapDefinition::GetTypeColor(FName Type) const
{
	const FLinearColor* Found = TypeColors.Find(Type);
	return Found ? *Found : DefaultRoomColor;
}

TArray<FName> UDeckMapDefinition::FindRoute(FName From, FName To,
	TFunctionRef<bool(const FDeckMapLink&)> IsLinkUsable,
	TFunctionRef<bool(FName)> IsRoomUsable,
	TFunctionRef<bool(const FDeckMapLink&)> IsLinkBothWays) const
{
	TArray<FName> Result;
	if (From.IsNone() || To.IsNone())
	{
		return Result;
	}
	if (From == To)
	{
		Result.Add(From);
		return Result;
	}

	// Room positions in 3D (plan metres + floor height) for the distances.
	TMap<FName, FVector> Positions;
	for (const FDeckMapDeck& Deck : Decks)
	{
		for (const FDeckMapRoom& Room : Deck.Rooms)
		{
			const FVector2D P = GetRoomAnchor(Room);
			Positions.Add(Room.Id, FVector(P.X, P.Y, Deck.FloorZ));
		}
	}
	if (!Positions.Contains(From) || !Positions.Contains(To))
	{
		return Result;
	}

	struct FEdge { FName To; double Cost; };
	TMap<FName, TArray<FEdge>> Graph;
	for (const FDeckMapLink& Link : Links)
	{
		const FVector* A = Positions.Find(Link.From);
		const FVector* B = Positions.Find(Link.To);
		if (!A || !B || !IsLinkUsable(Link))
		{
			continue;
		}
		const float* Extra = LinkKindExtraCost.Find(Link.Kind);
		double Cost = FVector::Dist(*A, *B);
		if (Extra)
		{
			Cost = *Extra < 0.f ? Cost * 0.25 : Cost + *Extra;
		}
		Cost = FMath::Max(Cost, 0.1);
		Graph.FindOrAdd(Link.From).Add({ Link.To, Cost });
		if (IsLinkBothWays(Link))
		{
			Graph.FindOrAdd(Link.To).Add({ Link.From, Cost });
		}
	}

	// Dijkstra (maps have at most a few hundred rooms).
	TMap<FName, double> Dist;
	TMap<FName, FName> Prev;
	TSet<FName> Done;
	Dist.Add(From, 0.0);
	while (true)
	{
		FName Current = NAME_None;
		double CurrentDist = TNumericLimits<double>::Max();
		for (const TPair<FName, double>& Pair : Dist)
		{
			if (!Done.Contains(Pair.Key) && Pair.Value < CurrentDist)
			{
				Current = Pair.Key;
				CurrentDist = Pair.Value;
			}
		}
		if (Current.IsNone() || Current == To)
		{
			break;
		}
		Done.Add(Current);

		if (const TArray<FEdge>* Edges = Graph.Find(Current))
		{
			for (const FEdge& Edge : *Edges)
			{
				if (Done.Contains(Edge.To) || (Edge.To != To && !IsRoomUsable(Edge.To)))
				{
					continue;
				}
				const double NewDist = CurrentDist + Edge.Cost;
				double* Known = Dist.Find(Edge.To);
				if (!Known || NewDist < *Known)
				{
					Dist.Add(Edge.To, NewDist);
					Prev.Add(Edge.To, Current);
				}
			}
		}
	}

	if (!Prev.Contains(To))
	{
		return Result;
	}
	for (FName Step = To; !Step.IsNone(); )
	{
		Result.Insert(Step, 0);
		if (Step == From)
		{
			break;
		}
		const FName* P = Prev.Find(Step);
		Step = P ? *P : NAME_None;
	}
	return Result;
}
