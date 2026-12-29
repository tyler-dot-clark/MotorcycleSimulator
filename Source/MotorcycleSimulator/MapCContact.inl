// FC IDs are source identities, never QT/WO enum values. Keep lane memory
// across a junction without projecting the motorcycle onto a prescribed exit.
namespace MapCContact
{
	// The widening moves side-road section rings along their own tangent.
	// Reproject the contact onto the unchanged surveyed axis for the road
	// address only. Never project the wheel position, Z, normal or material.
	static double SurveyStation(const FireTowerData::Mesh& Data,const Saddle::FRoad& R,double S,FVector P)
	{
		if (!R.bHighwayArm || (S-R.Begin>36. && R.End-S>36.)) return S;
		for (int32 I=0;I<2;++I)
		{
			const auto K=Data.At(FMath::Clamp(S,R.Begin,R.End));
			S=FMath::Clamp(S+(P.X-K.X)*K.TX+(P.Y-K.Y)*K.TY,R.Begin,R.End);
		}
		return S;
	}

	static FCountyPosition Footprint(const FireTowerData::Mesh& Data,const FireTowerData::Hit& H,
		FVector Heading,const FCountyPosition& Last,FVector Position)
	{
		FCountyPosition Site;
		const auto& Info=Saddle::FaceInfo(H.FaceIndex);
		Site.Edge=INDEX_NONE;
		Site.MaterialId=uint8(Info.Material);
		Site.SurfaceRole=H.Role;
		Site.Recovery=H.Recovery;
		Site.Z=H.Z;
		const FVector F=Heading.GetSafeNormal2D();
		Site.Grade=-(H.NX*F.X+H.NY*F.Y)/H.NZ;
		if (Info.Role==5)
		{
			Site.Node=Saddle::JunctionNode(int32(Info.Junction));
			if (Site.Node==INDEX_NONE) return Site;
			const auto* Previous=Last.bValid ? Saddle::ByRoad(Last.RoadId) : nullptr;
			if (Previous && Previous->Edge==Last.Edge &&
				(Previous->StartNode==Site.Node || Previous->EndNode==Site.Node))
			{
				Site.Edge=Last.Edge;
				Site.RoadId=Last.RoadId;
				Site.Direction=Last.Direction;
				Site.D=Last.D;
				Site.Offset=Last.Offset;
			}
			else
			{
				// Contact acquired inside a patch (e.g. touchdown) has no
				// approach memory. Select a label by heading, without granting
				// spawn authority or writing position, heading or controls.
				double Best=-1.;
				for (const auto& R:Saddle::Roads())
				{
					const bool Start=R.StartNode==Site.Node;
					if (!Start && R.EndNode!=Site.Node) continue;
					const auto& K=Data.Samples[Start ? R.First : R.First+R.Count-1];
					const double Along=K.TX*F.X+K.TY*F.Y;
					if (FMath::Abs(Along)<=Best) continue;
					Best=FMath::Abs(Along);
					Site.Edge=R.Edge;
					Site.RoadId=uint8(R.Road);
					Site.Direction=Along<0. ? -1 : 1;
					Site.D=Start ? 0. : R.Length;
				}
			}
			Site.bValid=Site.Edge!=INDEX_NONE;
			return Site;
		}
		if (H.Role!=FireTowerData::Lane && H.Role!=FireTowerData::Shoulder && H.Role!=FireTowerData::Cap)
			return Site;
		const auto* R=Saddle::ByRoad(Info.Road);
		if (!R) return Site;
		Site.Edge=R->Edge;
		Site.RoadId=uint8(R->Road);
		Site.D=FMath::Clamp(SurveyStation(Data,*R,H.S,Position)-R->Begin,0.,R->Length);
		Site.Offset=H.Offset;
		const auto K=Data.At(FMath::Clamp(R->Begin+Site.D,R->Begin,R->End));
		const double Along=K.TX*F.X+K.TY*F.Y;
		Site.Direction=FMath::Abs(Along)<.1 && Last.bValid && Last.Edge==Site.Edge ?
			Last.Direction : (Along<0. ? -1 : 1);
		Site.bValid=true;
		return Site;
	}

	static bool Supported(const FireTowerData::Mesh& Data,const FTransform& Pose,uint32 Road,int32 Sign)
	{
		const auto P=Pose.GetLocation()*.01-FVector(0.,0.,.96);
		const auto F=Pose.GetRotation().GetForwardVector();
		for (double Along:{0.,-.5,.5})
		{
			const auto Site=P+F*(Along*WheelDynamics::WheelbaseM);
			FireTowerData::Hit H;
			if (!Data.Query(Site.X,Site.Y,H) || !H.Recovery || H.Role!=FireTowerData::Lane ||
				H.Road!=Road || FMath::Abs(Site.Z-H.Z)>.25) return false;
			const auto K=Data.At(H.S);
			if ((K.TX*F.X+K.TY*F.Y)*Sign<.95) return false;
		}
		return true;
	}

	static bool Spawn(const FireTowerData::Mesh& Data,double Station,int32 Sign,FTransform& Out)
	{
		const auto* R=Saddle::AtStation(Station);
		if (!R || (Sign!=1 && Sign!=-1)) return false;
		const auto K=Data.At(Station);
		const FVector F(K.TX*Sign,K.TY*Sign,0.);
		FVector P=FVector(K.X,K.Y,K.Z)+FVector(-F.Y,F.X,0.)*R->DriveOffset(Station-R->Begin,R->HalfWidth*.30);
		FireTowerData::Hit H;
		if (!Data.Query(P.X,P.Y,H) || !H.Recovery || H.Road!=R->Road ||
			FMath::Abs(SurveyStation(Data,*R,H.S,P)-Station)>.5 || !(H.NZ>1.e-8)) return false;
		P.Z=H.Z+.96;
		const FVector Forward(F.X,F.Y,-(H.NX*F.X+H.NY*F.Y)/H.NZ);
		const FTransform Pose(Forward.Rotation(),P*100.);
		if (!Supported(Data,Pose,R->Road,Sign)) return false;
		Out=Pose;
		return true;
	}
}
